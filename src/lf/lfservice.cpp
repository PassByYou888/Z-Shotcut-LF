/*
 * Copyright (c) 2026 Z-Series contributors
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#include "lf/lfservice.h"

#include "Logger.h"
#include "api/apicatalog.h"
#include "api/apijobs.h"
#include "api/apiinvoker.h"
#include "api/apiobject.h"
#include "api/apiproject.h"
#include "api/shotcutapi.h"
#include "lf/LingoFuse.h"
#include "mainwindow.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QElapsedTimer>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QJsonValue>
#include <QMetaObject>
#include <QMetaProperty>
#include <QStringList>
#include <QThread>
#include <QTimer>

#include <chrono>
#include <exception>
#include <functional>
#include <future>
#include <memory>
#include <thread>

namespace Shotcut {
namespace Lf {

namespace {

constexpr int kProtocolVersion = 1;
constexpr int kDefaultExportTimeoutSeconds = 600;

struct ServiceError : public std::exception
{
    ServiceError(const QString &c, const QString &m)
        : code(c)
        , message(m)
        , m_utf8(m.toUtf8())
    {}
    const char *what() const noexcept override { return m_utf8.constData(); }
    QString code;
    QString message;
    QByteArray m_utf8;
};

LfService *g_service = nullptr;

// ---------------------------------------------------------------- payload io

QByteArray readPayload(void *hnd)
{
    if (!hnd)
        return QByteArray();
    const int64_t size = LF_GetSize(static_cast<TDataHnd>(hnd));
    if (size <= 0)
        return QByteArray();
    QByteArray buf(int(size) + 1, '\0');
    const int64_t got
        = LF_ReadStringBytes(static_cast<TDataHnd>(hnd), buf.data(), int64_t(buf.size()));
    if (got <= 0)
        return QByteArray();
    buf.truncate(int(got));
    while (!buf.isEmpty()
           && (buf.endsWith('\0') || buf.endsWith('\n') || buf.endsWith('\r')))
        buf.chop(1);
    return buf;
}

void writePayload(void *hnd, const QByteArray &text)
{
    if (!hnd)
        return;
    LF_SetPos(static_cast<TDataHnd>(hnd), 0);
    LF_WriteStringBytes(static_cast<TDataHnd>(hnd), text.constData(), int64_t(text.size()));
}

// ---------------------------------------------------------------- threading

// Runs fn on the GUI thread and blocks the calling LingoFuse worker thread
// until it returns. The Shotcut scripting API is only safe on the GUI thread.
QJsonObject callOnMainThread(const std::function<QJsonObject()> &fn)
{
    if (!QCoreApplication::instance() || QCoreApplication::closingDown())
        throw ServiceError(QStringLiteral("shutting_down"), QStringLiteral("Shotcut is shutting down."));
    if (QThread::currentThread() == qApp->thread())
        return fn();
    QJsonObject result;
    std::exception_ptr failure;
    bool invoked = QMetaObject::invokeMethod(
        qApp,
        [&]() {
            try {
                result = fn();
            } catch (...) {
                failure = std::current_exception();
            }
        },
        Qt::BlockingQueuedConnection);
    if (!invoked)
        throw ServiceError(QStringLiteral("unavailable"), QStringLiteral("The Shotcut UI thread is not available."));
    if (failure)
        std::rethrow_exception(failure);
    return result;
}

// ---------------------------------------------------------------- state / api helpers

QVariantMap stateOf(QObject *object)
{
    QVariantMap result;
    const QMetaObject *mo = object->metaObject();
    for (int i = QObject::staticMetaObject.propertyCount(); i < mo->propertyCount(); ++i) {
        const QMetaProperty property = mo->property(i);
        const QVariant value = property.read(object);
        if (value.metaType().flags().testFlag(QMetaType::PointerToQObject)) {
            if (auto child = value.value<QObject *>())
                result[property.name()] = stateOf(child);
        } else {
            result[property.name()] = value;
        }
    }
    return result;
}

QJsonObject invokeOnMain(const QString &path, const QVariant &args)
{
    using namespace Shotcut::Api;
    HostCallScope hostCall;
    const InvokeResult invoked = invokePath(&ShotcutApi::singleton(), path, args);
    if (!invoked.ok) {
        throw ServiceError(invoked.errorCode.isEmpty() ? QStringLiteral("api_error")
                                                       : invoked.errorCode,
                           invoked.errorMessage);
    }
    return QJsonObject{{"status", QStringLiteral("ok")},
                       {"result", QJsonValue::fromVariant(invoked.value)},
                       {"revision", ShotcutApi::singleton().revision()}};
}

// Maps a request "args" member (array for positional args, object for named args)
// to the QVariant form expected by Shotcut::Api::invokePath().
QVariant requestArgs(const QJsonObject &request)
{
    if (!request.contains(QStringLiteral("args")))
        return QVariantList();
    const QJsonValue value = request.value(QStringLiteral("args"));
    if (value.isArray())
        return value.toVariant().toList();
    if (value.isObject())
        return value.toVariant().toMap();
    throw ServiceError(QStringLiteral("invalid_request"),
                       QStringLiteral("\"args\" must be an array (positional) or an object (named)."));
}

// ---------------------------------------------------------------- LF callbacks

void LF_CDECL cbPing(void *, void *input, void *output)
{
    if (g_service)
        g_service->handleCall(QByteArrayLiteral("ping"), input, output);
}

void LF_CDECL cbInfo(void *, void *input, void *output)
{
    if (g_service)
        g_service->handleCall(QByteArrayLiteral("info"), input, output);
}

void LF_CDECL cbState(void *, void *input, void *output)
{
    if (g_service)
        g_service->handleCall(QByteArrayLiteral("state"), input, output);
}

void LF_CDECL cbCapabilities(void *, void *input, void *output)
{
    if (g_service)
        g_service->handleCall(QByteArrayLiteral("capabilities"), input, output);
}

void LF_CDECL cbInvoke(void *, void *input, void *output)
{
    if (g_service)
        g_service->handleCall(QByteArrayLiteral("invoke"), input, output);
}

void LF_CDECL cbOpen(void *, void *input, void *output)
{
    if (g_service)
        g_service->handleCall(QByteArrayLiteral("open"), input, output);
}

void LF_CDECL cbSave(void *, void *input, void *output)
{
    if (g_service)
        g_service->handleCall(QByteArrayLiteral("save"), input, output);
}

void LF_CDECL cbExport(void *, void *input, void *output)
{
    if (g_service)
        g_service->handleCall(QByteArrayLiteral("export"), input, output);
}

void LF_CDECL cbShutdown(void *, void *input, void *output)
{
    if (g_service)
        g_service->handleCall(QByteArrayLiteral("shutdown"), input, output);
}

void LF_CDECL cbEdit(void *, void *input, void *output)
{
    if (g_service)
        g_service->handleCall(QByteArrayLiteral("edit"), input, output);
}

struct ApiEntry
{
    const char *name;
    const char *description;
    LF_CallFunc callback;
};

const ApiEntry kApis[] = {
    {"ping", "Liveness check; returns {\"pong\":true}.", cbPing},
    {"info",
     "Service and project summary: version, endpoint, project file, profile, revision, jobs, uptime.",
     cbInfo},
    {"state",
     "Live state of Shotcut: project, player, timeline, playlist, markers, jobs.",
     cbState},
    {"capabilities",
     "Describes the Shotcut scripting API. Request {} for everything, or {\"path\":\"timeline\"} "
     "for an object or member (e.g. \"timeline.appendClip\").",
     cbCapabilities},
    {"invoke",
     "Calls any Shotcut scripting API member. Request: {\"path\":\"timeline.appendClip\","
     "\"args\":{...named...}} or \"args\":[...positional...]. Response data: {status, result, "
     "revision} or error {code, message}.",
     cbInvoke},
    {"open", "Opens a project (.mlt) or media file in Shotcut. Request: {\"path\":\"...\"}.", cbOpen},
    {"save",
     "Saves the project. Request: {\"path\":\"...optional...\",\"withRelativePaths\":true}.",
     cbSave},
    {"export",
     "Starts a timeline export and waits for completion by default. Request: {\"target\":"
     "\"C:/out.mp4\",\"preset\":\"default\",\"overwrite\":false,\"wait\":true,\"timeout_s\":600}.",
     cbExport},
    {"edit",
     "Opens the embedded Shotcut editor window for the input media/GIF/project, waits until "
     "the user clicks the confirm button, exports the edited result and returns it. Request: "
     "{\"inputs\":[\"C:/in.mp4\"],\"output\":\"C:/out.mp4\",\"preset\":\"default\","
     "\"project\":\"C:/tmp/edit.mlt\",\"overwrite\":true,\"timeout_s\":0}.",
     cbEdit},
    {"shutdown", "Stops Shotcut gracefully.", cbShutdown},
};

} // namespace

// ---------------------------------------------------------------- LfService

LfService::LfService(const QString &endpoint, const QString &appName, QObject *parent)
    : QObject(parent)
    , m_endpoint(endpoint)
    , m_appName(appName)
{}

LfService::~LfService()
{
    stop();
}

bool LfService::start(QString *error)
{
    if (m_running)
        return true;
    if (m_endpoint.isEmpty())
        m_endpoint = QStringLiteral("ipc:shotcut");
    if (m_appName.isEmpty())
        m_appName = QStringLiteral("Shotcut");

    // Prepare the LingoFuse service on a dedicated thread rather than on the
    // Qt GUI thread. LF_PrepareDone() blocks while the LF "simulated main
    // thread" boots C4 and local IPC; doing that from the GUI thread proved
    // unreliable inside the Qt startup sequence (the IPC liveness probe
    // intermittently timed out and endless repair loops followed), while a
    // plain thread starts cleanly every time.
    auto result = std::make_shared<std::promise<bool>>();
    auto errorText = std::make_shared<QString>();
    auto ready = result->get_future();
    std::thread([this, result, errorText]() {
        QString err;
        const bool ok = startBlocking(&err);
        *errorText = err;
        result->set_value(ok);
    }).detach();

    if (ready.wait_for(std::chrono::seconds(150)) != std::future_status::ready) {
        if (error)
            *error = QStringLiteral("Timed out waiting for the LingoFuse service to start.");
        LOG_WARNING() << "LingoFuse service failed to start: timed out";
        return false;
    }
    const bool ok = ready.get();
    if (!ok && error)
        *error = *errorText;
    return ok;
}

bool LfService::startBlocking(QString *error)
{
    if (m_endpoint.isEmpty())
        m_endpoint = QStringLiteral("ipc:shotcut");
    if (m_appName.isEmpty())
        m_appName = QStringLiteral("Shotcut");
    m_endpointUtf8 = m_endpoint.toUtf8();
    m_appNameUtf8 = m_appName.toUtf8();

    auto fail = [&](const QString &message) {
        if (error)
            *error = message;
        LOG_WARNING() << "LingoFuse service failed to start:" << message;
        stop();
        return false;
    };

    // The LF local IPC layer health-checks its server queue while
    // LF_PrepareDone() is running. On a busy GUI startup (MLT plugin scan,
    // QML loading) that probe occasionally times out, after which LF enters
    // its repair mode; give it a few clean attempts before giving up.
    QString lastError;
    for (int attempt = 1; attempt <= 5; ++attempt) {
        if (!LF_LoadLibrary())
            return fail(QStringLiteral("LingoFuse64.dll was not found next to shotcut.exe."));

        LF_SetOption("Quiet", "True");
        LF_ResetPrepare();
        if (LF_PrepareService(m_endpointUtf8.constData(), m_endpointUtf8.constData()) != 1) {
            lastError = QStringLiteral("LF_PrepareService failed for endpoint %1.").arg(m_endpoint);
        } else {
            m_app = LF_CreateApp(m_appNameUtf8.constData(),
                                 "Z-Shotcut-LF LingoFuse control service");
            if (!m_app) {
                lastError = QStringLiteral("LF_CreateApp failed.");
            } else if (LF_PrepareClient(m_endpointUtf8.constData(), m_app) < 0) {
                lastError = QStringLiteral("LF_PrepareClient failed for endpoint %1.").arg(m_endpoint);
            } else {
                lastError.clear();
                for (const auto &api : kApis) {
                    if (LF_RegisterCall(m_app, api.name, api.description, nullptr, api.callback) != 1) {
                        lastError = QStringLiteral("LF_RegisterCall failed for \"%1\".")
                                        .arg(QString::fromLatin1(api.name));
                        break;
                    }
                }
            }
        }

        if (lastError.isEmpty()) {
            g_service = this;
            if (LF_PrepareDone() == 1) {
                m_startedMs = QDateTime::currentMSecsSinceEpoch();
                m_running = true;
                LOG_INFO() << "LingoFuse service listening on" << m_endpoint << "app" << m_appName
                           << "with" << int(sizeof(kApis) / sizeof(kApis[0])) << "APIs";
                return true;
            }
            g_service = nullptr;
            lastError = QStringLiteral("LF_PrepareDone failed; is another service using %1?")
                            .arg(m_endpoint);
        }

        LOG_WARNING() << "LingoFuse start attempt" << attempt << "failed:" << lastError;
        // Tear down whatever was half-initialised before the next attempt.
        if (m_app) {
            LF_FreeApp(m_app);
            m_app = nullptr;
        }
        LF_Shutdown();
        LF_FreeLibrary();
        QThread::msleep(800);
    }
    return fail(lastError);
}

void LfService::stop()
{
    if (g_service == this)
        g_service = nullptr;
    if (m_app) {
        for (const auto &api : kApis)
            LF_Unregister(m_app, api.name);
        LF_FreeApp(m_app);
        m_app = nullptr;
    }
    if (m_running) {
        LF_Shutdown();
        LF_FreeLibrary();
        m_running = false;
    }
}

void LfService::handleCall(const QByteArray &api, void *input, void *output)
{
    QElapsedTimer timer;
    timer.start();
    ++m_requests;

    const QString apiName = QString::fromLatin1(api);
    LOG_INFO() << "LingoFuse call" << apiName;
    QJsonObject data;
    QJsonObject errorObj;
    bool ok = true;

    try {
        QJsonObject request;
        const QByteArray raw = readPayload(input);
        if (!raw.isEmpty()) {
            QJsonParseError parseError;
            const QJsonDocument doc = QJsonDocument::fromJson(raw, &parseError);
            if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
                throw ServiceError(QStringLiteral("invalid_request"),
                                   QStringLiteral("Request must be a JSON object: %1")
                                       .arg(parseError.errorString()));
            }
            request = doc.object();
        }

        if (api == QByteArrayLiteral("ping")) {
            data = QJsonObject{{"pong", true}};
        } else if (api == QByteArrayLiteral("shutdown")) {
            data = QJsonObject{{"stopping", true}};
        } else {
            data = dispatch(apiName, request);
        }
    } catch (const ServiceError &e) {
        ok = false;
        errorObj = QJsonObject{{"code", e.code}, {"message", e.message}};
    } catch (const std::exception &e) {
        ok = false;
        errorObj = QJsonObject{{"code", QStringLiteral("internal")},
                               {"message", QString::fromUtf8(e.what())}};
    } catch (...) {
        ok = false;
        errorObj = QJsonObject{{"code", QStringLiteral("internal")},
                               {"message", QStringLiteral("Unknown error.")}};
    }

    QJsonObject response;
    response["ok"] = ok;
    response["v"] = kProtocolVersion;
    response["api"] = apiName;
    if (ok)
        response["data"] = data;
    else {
        ++m_errors;
        response["error"] = errorObj;
    }
    response["meta"] = QJsonObject{{"api", apiName},
                                   {"elapsed_ms", double(timer.elapsed())},
                                   {"ts", double(QDateTime::currentSecsSinceEpoch())}};

    const QByteArray payload = QJsonDocument(response).toJson(QJsonDocument::Compact);
    writePayload(output, payload);
    LOG_INFO() << "LingoFuse call" << apiName << "done ok=" << ok << "bytes=" << payload.size();

    if (api == QByteArrayLiteral("shutdown")) {
        LOG_INFO() << "LingoFuse shutdown requested";
        // Give the LingoFuse worker time to transmit this response before the event loop exits.
        QTimer::singleShot(600, qApp, []() { QCoreApplication::exit(0); });
    }
}

QJsonObject LfService::dispatch(const QString &api, const QJsonObject &request)
{
    if (!QCoreApplication::instance()
        || !QCoreApplication::instance()->property("lfUiReady").toBool())
        throw ServiceError(QStringLiteral("unavailable"),
                           QStringLiteral("Shotcut is still starting; try again shortly."));
    if (api == QLatin1String("info"))
        return apiInfo();
    if (api == QLatin1String("state"))
        return apiState();
    if (api == QLatin1String("capabilities"))
        return apiCapabilities(request);
    if (api == QLatin1String("invoke"))
        return apiInvoke(request);
    if (api == QLatin1String("open"))
        return apiOpen(request);
    if (api == QLatin1String("save"))
        return apiSave(request);
    if (api == QLatin1String("export"))
        return apiExport(request);
    if (api == QLatin1String("edit"))
        return apiEdit(request);
    throw ServiceError(QStringLiteral("not_found"), QStringLiteral("Unknown API: %1").arg(api));
}

QJsonObject LfService::apiInfo()
{
    return callOnMainThread([this]() {
        auto &api = Shotcut::Api::ShotcutApi::singleton();
        auto *project = api.project();
        QVariantMap projectInfo;
        if (project) {
            projectInfo["fileName"] = project->fileName();
            projectInfo["name"] = project->name();
            projectInfo["isModified"] = project->isModified();
            projectInfo["projectFolder"] = project->projectFolder();
            projectInfo["profile"] = project->profile();
        }
        return QJsonObject{
            {"service", QStringLiteral("Z-Shotcut-LF")},
            {"protocol", kProtocolVersion},
            {"endpoint", m_endpoint},
            {"app", m_appName},
            {"shotcutVersion", QCoreApplication::applicationVersion()},
            {"apiVersion", api.apiVersion()},
            {"revision", api.revision()},
            {"pid", double(QCoreApplication::applicationPid())},
            {"uptime_ms",
             double(QDateTime::currentMSecsSinceEpoch() - m_startedMs)},
            {"requests", double(m_requests.load())},
            {"errors", double(m_errors.load())},
            {"jobs", api.jobs() ? api.jobs()->count() : 0},
            {"project", QJsonValue::fromVariant(projectInfo)},
        };
    });
}

QJsonObject LfService::apiState()
{
    return callOnMainThread([]() {
        Shotcut::Api::HostCallScope hostCall;
        QVariantMap state = stateOf(&Shotcut::Api::ShotcutApi::singleton());
        state["revision"] = Shotcut::Api::ShotcutApi::singleton().revision();
        return QJsonObject::fromVariantMap(state);
    });
}

QJsonObject LfService::apiCapabilities(const QJsonObject &request)
{
    using namespace Shotcut::Api;
    const QString path = request.value(QStringLiteral("path")).toString();
    const QList<ObjectInfo> catalog = apiCatalog();
    QJsonObject data;
    if (path.isEmpty()) {
        QVariantList objects;
        for (const auto &object : catalog)
            objects.append(toVariant(object));
        data["items"] = QJsonValue::fromVariant(objects);
        return data;
    }
    for (const auto &object : catalog) {
        if (object.path == path) {
            data["item"] = QJsonValue::fromVariant(toVariant(object));
            return data;
        }
    }
    if (const MemberInfo *member = findMember(catalog, path)) {
        data["item"] = QJsonValue::fromVariant(toVariant(*member));
        return data;
    }
    throw ServiceError(QStringLiteral("not_found"),
                       QStringLiteral("\"%1\" is not part of the API.").arg(path));
}

QJsonObject LfService::apiInvoke(const QJsonObject &request)
{
    const QString path = request.value(QStringLiteral("path")).toString();
    if (path.isEmpty())
        throw ServiceError(QStringLiteral("invalid_request"),
                           QStringLiteral("\"path\" is required."));
    const QVariant args = requestArgs(request);
    return callOnMainThread([path, args]() { return invokeOnMain(path, args); });
}

QJsonObject LfService::apiOpen(const QJsonObject &request)
{
    const QString path = request.value(QStringLiteral("path")).toString();
    if (path.isEmpty())
        throw ServiceError(QStringLiteral("invalid_request"),
                           QStringLiteral("\"path\" is required."));
    const QFileInfo info(path);
    if (!info.exists())
        throw ServiceError(QStringLiteral("not_found"),
                           QStringLiteral("File does not exist: %1").arg(path));
    const QString absolute = info.absoluteFilePath();
    return callOnMainThread([absolute]() {
        MAIN.openMultiple(QStringList() << absolute);
        return QJsonObject{{"fileName", MAIN.fileName()},
                           {"revision", Shotcut::Api::ShotcutApi::singleton().revision()}};
    });
}

QJsonObject LfService::apiSave(const QJsonObject &request)
{
    const QString path = request.value(QStringLiteral("path")).toString();
    const bool withRelativePaths
        = request.value(QStringLiteral("withRelativePaths")).toBool(true);
    return callOnMainThread([path, withRelativePaths]() {
        bool saved = false;
        QString file = path;
        if (file.isEmpty()) {
            if (MAIN.fileName().isEmpty())
                throw ServiceError(QStringLiteral("invalid_request"),
                                   QStringLiteral("The project has no file name; pass \"path\"."));
            saved = MAIN.on_actionSave_triggered();
            file = MAIN.fileName();
        } else {
            saved = MAIN.saveXML(file, withRelativePaths);
        }
        if (!saved)
            throw ServiceError(QStringLiteral("save_failed"),
                               QStringLiteral("Shotcut could not save the project."));
        return QJsonObject{{"saved", true},
                           {"file", file},
                           {"revision", Shotcut::Api::ShotcutApi::singleton().revision()}};
    });
}

QJsonObject LfService::apiExport(const QJsonObject &request)
{
    using namespace Shotcut::Api;
    const QString target = request.value(QStringLiteral("target")).toString();
    if (target.isEmpty())
        throw ServiceError(QStringLiteral("invalid_request"),
                           QStringLiteral("\"target\" is required."));
    const QString preset = request.value(QStringLiteral("preset")).toString(QStringLiteral("default"));
    const bool overwrite = request.value(QStringLiteral("overwrite")).toBool(false);
    const bool wait = request.value(QStringLiteral("wait")).toBool(true);
    const int timeoutSeconds
        = request.value(QStringLiteral("timeout_s")).toInt(kDefaultExportTimeoutSeconds);
    if (timeoutSeconds < 0)
        throw ServiceError(QStringLiteral("invalid_request"),
                           QStringLiteral("\"timeout_s\" must be >= 0."));

    const QVariantMap named{{QStringLiteral("target"), target},
                            {QStringLiteral("presetId"), preset},
                            {QStringLiteral("overwrite"), overwrite}};

    const QJsonObject started = callOnMainThread([named]() {
        return invokeOnMain(QStringLiteral("jobs.startExport"), named);
    });
    if (!wait)
        return started;

    const QJsonObject result = started.value(QStringLiteral("result")).toObject();
    QStringList ids;
    for (const QJsonValue &value : result.value(QStringLiteral("jobIds")).toArray())
        ids.append(value.toString());
    if (ids.isEmpty())
        return QJsonObject{{"started", started}};

    const qint64 deadlineMs
        = QDateTime::currentMSecsSinceEpoch() + qint64(timeoutSeconds) * 1000;
    QJsonArray snapshots;
    QStringList statuses;
    bool timedOut = false;
    while (true) {
        const QJsonObject polled = callOnMainThread([ids]() {
            HostCallScope hostCall;
            QJsonArray jobs;
            QStringList states;
            for (const QString &id : ids) {
                const InvokeResult invoked
                    = invokePath(&ShotcutApi::singleton(),
                                 QStringLiteral("jobs.job"),
                                 QVariantList() << id);
                if (invoked.ok)
                    jobs.append(QJsonValue::fromVariant(invoked.value));
                else
                    jobs.append(QJsonObject{{"id", id},
                                            {"status", QStringLiteral("unknown")},
                                            {"error", invoked.errorMessage}});
                states.append(jobs.last().toObject().value(QStringLiteral("status")).toString());
            }
            return QJsonObject{{"jobs", jobs}, {"states", QJsonValue::fromVariant(states)}};
        });

        bool allTerminal = true;
        statuses.clear();
        snapshots = polled.value(QStringLiteral("jobs")).toArray();
        for (const QJsonValue &state : polled.value(QStringLiteral("states")).toArray()) {
            const QString s = state.toString();
            statuses.append(s);
            if (s != QLatin1String("succeeded") && s != QLatin1String("failed")
                && s != QLatin1String("canceled"))
                allTerminal = false;
        }
        if (allTerminal)
            break;
        if (QDateTime::currentMSecsSinceEpoch() >= deadlineMs) {
            timedOut = true;
            break;
        }
        QThread::msleep(250);
    }

    QString overall = QStringLiteral("succeeded");
    for (const QString &s : statuses) {
        if (s == QLatin1String("failed")) {
            overall = s;
            break;
        }
        if (s == QLatin1String("canceled")) {
            overall = s;
            break;
        }
        if (s != QLatin1String("succeeded"))
            overall = timedOut ? QStringLiteral("timeout") : s;
    }

    QJsonObject data{{"target", result.value(QStringLiteral("target"))},
                     {"jobIds", QJsonValue::fromVariant(ids)},
                     {"status", overall},
                     {"timedOut", timedOut},
                     {"jobs", snapshots},
                     {"revision", started.value(QStringLiteral("revision"))}};
    return data;
}

QJsonObject LfService::apiEdit(const QJsonObject &request)
{
    QStringList inputs;
    const QJsonValue inputsValue = request.value(QStringLiteral("inputs"));
    if (inputsValue.isArray()) {
        for (const QJsonValue &value : inputsValue.toArray()) {
            const QString path = value.toString();
            if (!path.isEmpty())
                inputs.append(path);
        }
    } else if (!request.value(QStringLiteral("input")).toString().isEmpty()) {
        inputs.append(request.value(QStringLiteral("input")).toString());
    }
    if (inputs.isEmpty())
        throw ServiceError(QStringLiteral("invalid_request"),
                           QStringLiteral("At least one input file is required in \"inputs\"."));

    QStringList absoluteInputs;
    for (const QString &input : inputs) {
        const QFileInfo info(input);
        if (!info.exists() || !info.isFile())
            throw ServiceError(QStringLiteral("not_found"),
                               QStringLiteral("Input file does not exist: %1").arg(input));
        absoluteInputs.append(info.absoluteFilePath());
    }

    const QString output = request.value(QStringLiteral("output")).toString();
    if (output.isEmpty())
        throw ServiceError(QStringLiteral("invalid_request"),
                           QStringLiteral("\"output\" is required."));
    const QFileInfo outputInfo(output);
    if (outputInfo.isRelative())
        throw ServiceError(QStringLiteral("invalid_request"),
                           QStringLiteral("\"output\" must be an absolute path."));
    if (!QDir(outputInfo.absolutePath()).exists())
        throw ServiceError(QStringLiteral("invalid_request"),
                           QStringLiteral("Output directory does not exist: %1")
                               .arg(outputInfo.absolutePath()));
    const QString outputPath = outputInfo.absoluteFilePath();
    for (const QString &input : absoluteInputs) {
        if (QFileInfo(input).canonicalFilePath() == outputInfo.canonicalFilePath()
            && outputInfo.exists()) {
            throw ServiceError(QStringLiteral("invalid_request"),
                               QStringLiteral("\"output\" must not overwrite an input file."));
        }
    }

    const bool overwrite = request.value(QStringLiteral("overwrite")).toBool(true);
    QString preset = request.value(QStringLiteral("preset")).toString();
    if (preset.isEmpty()) {
        const QString suffix = outputInfo.suffix().toLower();
        if (suffix == QLatin1String("gif"))
            preset = QStringLiteral("stock:consumer/avformat/GIF");
        else if (suffix == QLatin1String("webp"))
            preset = QStringLiteral("stock:consumer/avformat/webp");
        else if (suffix == QLatin1String("webm"))
            preset = QStringLiteral("stock:consumer/avformat/webm");
        else
            preset = QStringLiteral("default");
    } else if (preset.compare(QLatin1String("gif"), Qt::CaseInsensitive) == 0) {
        preset = QStringLiteral("stock:consumer/avformat/GIF");
    }

    QString project = request.value(QStringLiteral("project")).toString();
    if (!project.isEmpty()) {
        const QFileInfo projectInfo(project);
        if (projectInfo.isRelative())
            throw ServiceError(QStringLiteral("invalid_request"),
                               QStringLiteral("\"project\" must be an absolute path."));
        if (!QDir(projectInfo.absolutePath()).exists())
            throw ServiceError(QStringLiteral("invalid_request"),
                               QStringLiteral("Project directory does not exist: %1")
                                   .arg(projectInfo.absolutePath()));
        project = projectInfo.absoluteFilePath();
    }

    const int timeoutSeconds = request.value(QStringLiteral("timeout_s")).toInt(0);
    if (timeoutSeconds < 0)
        throw ServiceError(QStringLiteral("invalid_request"),
                           QStringLiteral("\"timeout_s\" must be >= 0."));
    const int exportTimeoutSeconds
        = request.value(QStringLiteral("export_timeout_s")).toInt(kDefaultExportTimeoutSeconds);
    if (exportTimeoutSeconds < 0)
        throw ServiceError(QStringLiteral("invalid_request"),
                           QStringLiteral("\"export_timeout_s\" must be >= 0."));

    const QJsonObject options{{QStringLiteral("inputs"), QJsonValue::fromVariant(absoluteInputs)},
                              {QStringLiteral("output"), outputPath},
                              {QStringLiteral("project"), project},
                              {QStringLiteral("title"),
                               request.value(QStringLiteral("title")).toString()}};
    const QJsonObject started
        = callOnMainThread([options]() { return MAIN.beginEmbeddedEdit(options); });
    if (!started.value(QStringLiteral("started")).toBool()) {
        const QString code = started.value(QStringLiteral("error")).toString("failed");
        const QString message
            = started.value(QStringLiteral("message")).toString("Could not open the editor.");
        throw ServiceError(code, message);
    }
    const QString projectPath = started.value(QStringLiteral("project")).toString();

    QElapsedTimer timer;
    timer.start();
    while (true) {
        QThread::msleep(120);
        const QJsonObject state
            = callOnMainThread([]() { return MAIN.pollEmbeddedEdit(); });
        const QString phase = state.value(QStringLiteral("phase")).toString();

        if (phase == QLatin1String("cancelled")) {
            callOnMainThread([]() {
                MAIN.finishEmbeddedEdit(false);
                return QJsonObject{{QStringLiteral("done"), true}};
            });
            return QJsonObject{{QStringLiteral("status"), QStringLiteral("cancelled")},
                               {QStringLiteral("cancelled"), true},
                               {QStringLiteral("output"), QJsonValue::Null},
                               {QStringLiteral("project"), projectPath},
                               {QStringLiteral("preset"), preset}};
        }

        if (phase == QLatin1String("confirmed")) {
            const QJsonObject exportRequest{{QStringLiteral("target"), outputPath},
                                            {QStringLiteral("preset"), preset},
                                            {QStringLiteral("overwrite"), overwrite},
                                            {QStringLiteral("wait"), true},
                                            {QStringLiteral("timeout_s"), exportTimeoutSeconds}};
            QJsonObject exportData;
            QString exportError;
            try {
                exportData = apiExport(exportRequest);
            } catch (const std::exception &e) {
                exportError = QString::fromUtf8(e.what());
            }
            bool ok = exportError.isEmpty()
                      && exportData.value(QStringLiteral("status")).toString()
                             == QLatin1String("succeeded");
            const QFileInfo outputFile(outputPath);
            const qint64 size = outputFile.exists() ? outputFile.size() : 0;
            if (ok && size <= 0) {
                ok = false;
                exportError = QStringLiteral("The export produced an empty file.");
            }
            if (!ok && exportError.isEmpty()) {
                exportError = QStringLiteral("Export failed with status: %1")
                                  .arg(exportData.value(QStringLiteral("status"))
                                           .toString(QStringLiteral("unknown")));
            }
            const bool finalOk = ok;
            const QString finalError = exportError;
            callOnMainThread([finalOk, finalError]() {
                MAIN.finishEmbeddedEdit(finalOk, finalError);
                return QJsonObject{{QStringLiteral("done"), true}};
            });
            if (!ok)
                throw ServiceError(QStringLiteral("export_failed"), exportError);
            return QJsonObject{{QStringLiteral("status"), QStringLiteral("completed")},
                               {QStringLiteral("completed"), true},
                               {QStringLiteral("output"), outputPath},
                               {QStringLiteral("project"), projectPath},
                               {QStringLiteral("preset"), preset},
                               {QStringLiteral("size"), double(size)},
                               {QStringLiteral("format"), outputFile.suffix().toLower()},
                               {QStringLiteral("jobs"), exportData.value(QStringLiteral("jobs"))},
                               {QStringLiteral("revision"),
                                exportData.value(QStringLiteral("revision"))}};
        }

        if (timeoutSeconds > 0 && timer.elapsed() > qint64(timeoutSeconds) * 1000) {
            callOnMainThread([]() {
                MAIN.finishEmbeddedEdit(false, QStringLiteral("timeout"));
                return QJsonObject{{QStringLiteral("done"), true}};
            });
            throw ServiceError(QStringLiteral("timeout"),
                               QStringLiteral("Timed out waiting for the editor to finish."));
        }

        if (!state.value(QStringLiteral("active")).toBool()
            && phase != QLatin1String("editing") && phase != QLatin1String("confirmed")) {
            throw ServiceError(QStringLiteral("unavailable"),
                               QStringLiteral("The embedded editor session ended unexpectedly."));
        }
    }
}

} // namespace Lf
} // namespace Shotcut