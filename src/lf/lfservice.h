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

#ifndef SHOTCUT_LF_LFSERVICE_H
#define SHOTCUT_LF_LFSERVICE_H

#include <QJsonObject>
#include <QObject>
#include <QString>

#include <atomic>

namespace Shotcut {
namespace Lf {

// LingoFuse control service embedded in the Shotcut GUI process.
// Started by --lf-service; every call is marshalled onto the GUI thread so
// that the Shotcut scripting API (Shotcut::Api) is the single implementation
// of timeline/project/job editing.
class LfService : public QObject
{
    Q_OBJECT

public:
    explicit LfService(const QString &endpoint, const QString &appName, QObject *parent = nullptr);
    ~LfService() override;

    bool start(QString *error = nullptr);
    void stop();
    bool isRunning() const { return m_running; }

    // Called from the C ABI trampoline on a LingoFuse worker thread.
    void handleCall(const QByteArray &api, void *input, void *output);

private:
    bool startBlocking(QString *error);
    QJsonObject dispatch(const QString &api, const QJsonObject &request);
    QJsonObject apiInfo();
    QJsonObject apiState();
    QJsonObject apiCapabilities(const QJsonObject &request);
    QJsonObject apiInvoke(const QJsonObject &request);
    QJsonObject apiOpen(const QJsonObject &request);
    QJsonObject apiSave(const QJsonObject &request);
    QJsonObject apiExport(const QJsonObject &request);
    QJsonObject apiEdit(const QJsonObject &request);

    QString m_endpoint;
    QString m_appName;
    QByteArray m_endpointUtf8;
    QByteArray m_appNameUtf8;
    void *m_app = nullptr;
    bool m_running = false;
    qint64 m_startedMs = 0;
    std::atomic<qint64> m_requests{0};
    std::atomic<qint64> m_errors{0};
};

} // namespace Lf
} // namespace Shotcut

#endif // SHOTCUT_LF_LFSERVICE_H