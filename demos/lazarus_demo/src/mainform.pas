unit mainform;

{ Z-Shotcut-LF Pascal Demo — Lazarus / FPC GUI demo for the LingoFuse
  control service embedded in Z-Shotcut-LF (Shotcut --lf-service).

  UI layout lives in mainform.lfm (TfrmMain). All editing goes through
  TShotcutLFClient (lib\Z.Shotcut.LF.Client.pas) and the LingoFuse runtime
  DLLs in bin\. }

{$mode objfpc}{$H+}

interface

uses
  Classes, SysUtils, Forms, Controls, Graphics, Dialogs, StdCtrls, ExtCtrls,
  Z.Shotcut.LF.Client;

type
  { Executes a small script of Shotcut LF operations on a worker thread. }
  TShotcutWorker = class(TThread)
  private
    FClient: TShotcutLFClient;
    FOps: TStringList;
    FOutDir: string;
    FResults: TStringList;
    FAllOk: Boolean;
    FError: string;
    FLastClipId: string;
    procedure RecordResult(const Op: string; Ok: Boolean; const Resp: string);
    procedure ExecOp(const Op: string);
  protected
    procedure Execute; override;
  public
    constructor Create(AClient: TShotcutLFClient; AOps: TStringList; const AOutDir: string);
    destructor Destroy; override;
    property Results: TStringList read FResults;
    property AllOk: Boolean read FAllOk;
    property ErrorText: string read FError;
  end;

  TfrmMain = class(TForm)
    pnlTop: TPanel;
    lblEndpoint: TLabel;
    edtEndpoint: TEdit;
    btnConnect: TButton;
    btnDisconnect: TButton;
    btnShutdown: TButton;
    lblStatus: TLabel;
    pnlActions: TPanel;
    btnDemo: TButton;
    btnInfo: TButton;
    btnState: TButton;
    btnAddVideo: TButton;
    btnAddAudio: TButton;
    btnAppendA: TButton;
    btnAppendB: TButton;
    btnSplit: TButton;
    btnSave: TButton;
    btnExport: TButton;
    pnlBottom: TPanel;
    lblHint: TLabel;
    mmoLog: TMemo;
    tmrSync: TTimer;
    procedure FormCreate(Sender: TObject);
    procedure FormDestroy(Sender: TObject);
    procedure FormShow(Sender: TObject);
    procedure tmrSyncTimer(Sender: TObject);
    procedure btnConnectClick(Sender: TObject);
    procedure btnDisconnectClick(Sender: TObject);
    procedure btnShutdownClick(Sender: TObject);
    procedure btnDemoClick(Sender: TObject);
    procedure btnInfoClick(Sender: TObject);
    procedure btnStateClick(Sender: TObject);
    procedure btnAddVideoClick(Sender: TObject);
    procedure btnAddAudioClick(Sender: TObject);
    procedure btnAppendAClick(Sender: TObject);
    procedure btnAppendBClick(Sender: TObject);
    procedure btnSplitClick(Sender: TObject);
    procedure btnSaveClick(Sender: TObject);
    procedure btnExportClick(Sender: TObject);
  private
    FClient: TShotcutLFClient;
    FWorker: TShotcutWorker;
    FOutDir: string;
    FSelftestLog: string;
    FAutoClose: Boolean;
    FSelftestFailed: Boolean;
    procedure AppendLog(const S: string);
    procedure StartOps(AOps: TStringList; AAutoClose: Boolean);
    procedure FinishWorkerIfDone;
    procedure EnableActions(AEnabled: Boolean);
    function DemoScript(const AOutDir: string; AWithShutdown: Boolean): TStringList;
  public
  end;

var
  frmMain: TfrmMain;

implementation

{$R *.lfm}

{ ------------------------------------------------------------ TShotcutWorker }

constructor TShotcutWorker.Create(AClient: TShotcutLFClient; AOps: TStringList;
  const AOutDir: string);
begin
  FClient := AClient;
  FOps := TStringList.Create;
  FOps.Assign(AOps);
  FOutDir := AOutDir;
  FResults := TStringList.Create;
  FAllOk := True;
  FError := '';
  FLastClipId := '';
  inherited Create(False);
  FreeOnTerminate := False;
end;

destructor TShotcutWorker.Destroy;
begin
  FOps.Free;
  FResults.Free;
  inherited Destroy;
end;

procedure TShotcutWorker.RecordResult(const Op: string; Ok: Boolean; const Resp: string);
var
  line: string;
begin
  if Ok and ((Pos('"ok":false', Resp) > 0) or (Pos('"error":{', Resp) > 0)
      or (Pos('"status":"failed"', Resp) > 0)) then
    Ok := False;
  if Ok then
  begin
    line := '[OK]   ' + Op + ' -> ' + Resp;
    if Length(line) > 520 then
      line := Copy(line, 1, 520) + '...';
    FResults.Add(line);
  end
  else
  begin
    FAllOk := False;
    FError := Op + ': ' + FClient.LastError;
    FResults.Add('[FAIL] ' + FError);
  end;
end;

procedure TShotcutWorker.ExecOp(const Op: string);
var
  kind, p1, p2, resp, clipId: string;
  cpos: Integer;
  trackIndex, splitPos: Integer;
  ok: Boolean;
begin
  resp := '';
  cpos := Pos(':', Op);
  if cpos = 0 then
  begin
    kind := LowerCase(Op);
    p1 := '';
    p2 := '';
  end
  else
  begin
    kind := LowerCase(Copy(Op, 1, cpos - 1));
    p1 := Copy(Op, cpos + 1, MaxInt);
    p2 := '';
    if (kind <> 'save') and (kind <> 'export') then
    begin
      cpos := Pos(':', p1);
      if cpos > 0 then
      begin
        p2 := Copy(p1, cpos + 1, MaxInt);
        p1 := Copy(p1, 1, cpos - 1);
      end;
    end;
  end;

  if kind = 'info' then
  begin
    ok := FClient.Info(resp);
    RecordResult(Op, ok, resp);
  end
  else if kind = 'state' then
  begin
    ok := FClient.State(resp);
    RecordResult(Op, ok, resp);
  end
  else if kind = 'ping' then
  begin
    ok := FClient.Ping(resp);
    RecordResult(Op, ok, resp);
  end
  else if kind = 'addtrack' then
  begin
    ok := FClient.AddTrack(p1, p2, resp);
    RecordResult(Op, ok, resp);
  end
  else if kind = 'append' then
  begin
    trackIndex := StrToIntDef(p1, 0);
    ok := FClient.AppendClip(trackIndex, p2, resp);
    if ok then
    begin
      clipId := ShotcutLFJsonString(resp, 'id');
      if clipId <> '' then
        FLastClipId := clipId;
    end;
    RecordResult(Op, ok, resp);
  end
  else if kind = 'split' then
  begin
    clipId := p1;
    if (clipId = '') or SameText(clipId, 'last') then
      clipId := FLastClipId;
    splitPos := StrToIntDef(p2, 45);
    if clipId = '' then
    begin
      RecordResult(Op, False, '');
      FError := Op + ': no clip id from a previous append op';
      FResults.Strings[FResults.Count - 1] := '[FAIL] ' + FError;
    end
    else
    begin
      ok := FClient.SplitClip(clipId, splitPos, resp);
      RecordResult(Op, ok, resp);
    end;
  end
  else if kind = 'save' then
  begin
    ok := FClient.SaveProject(p1, resp);
    RecordResult(Op, ok, resp);
  end
  else if kind = 'export' then
  begin
    ok := FClient.ExportVideo(p1, resp, 'default', 180);
    RecordResult(Op, ok, resp);
  end
  else if kind = 'shutdown' then
  begin
    ok := FClient.ShutdownService(resp);
    RecordResult(Op, ok, resp);
  end
  else
  begin
    RecordResult(Op, False, 'unknown demo op');
    FError := 'unknown demo op: ' + Op;
  end;
end;

procedure TShotcutWorker.Execute;
var
  i: Integer;
  op: string;
begin
  FAllOk := True;
  for i := 0 to FOps.Count - 1 do
  begin
    op := Trim(FOps[i]);
    if op = '' then
      Continue;
    ExecOp(op);
    if not FAllOk then
      Break;
  end;
end;

{ --------------------------------------------------------------- TfrmMain }

procedure TfrmMain.FormCreate(Sender: TObject);
var
  i: Integer;
  param, ep: string;
begin
  FOutDir := ExtractFilePath(ExpandFileName(ParamStr(0)));
  FSelftestLog := '';
  ep := SHOTCUT_LF_DEFAULT_ENDPOINT;
  for i := 1 to ParamCount do
  begin
    param := ParamStr(i);
    if Copy(param, 1, 11) = '--selftest=' then
      FSelftestLog := Copy(param, 12, MaxInt)
    else if Copy(param, 1, 11) = '--outdir=' then
      FOutDir := IncludeTrailingPathDelimiter(Copy(param, 10, MaxInt))
    else if Copy(param, 1, 11) = '--endpoint=' then
      ep := Copy(param, 12, MaxInt);
  end;
  FClient := TShotcutLFClient.Create(ep);
  edtEndpoint.Text := ep;
  FAutoClose := False;
  FSelftestFailed := False;
  FWorker := nil;
  tmrSync.Enabled := True;
  AppendLog('Z-Shotcut-LF Pascal Demo 就绪。输出目录：' + FOutDir);
end;

procedure TfrmMain.FormDestroy(Sender: TObject);
begin
  tmrSync.Enabled := False;
  if FWorker <> nil then
  begin
    FWorker.WaitFor;
    FreeAndNil(FWorker);
  end;
  FreeAndNil(FClient);
end;

procedure TfrmMain.FormShow(Sender: TObject);
var
  ops: TStringList;
begin
  if FSelftestLog = '' then
    Exit;
  // Automated self-test path: connect on the GUI thread (PrepareDone is
  // non-blocking with Wait_Connection_ReadyOk=False) then run the demo
  // script on a worker thread and write the log when finished.
  AppendLog('自检模式启动，端点：' + FClient.Endpoint);
  if not FClient.Connect then
  begin
    AppendLog('连接失败：' + FClient.LastError);
    FSelftestFailed := True;
    FAutoClose := True;
    Exit;
  end;
  lblStatus.Caption := '状态：已连接（等待服务）';
  ops := DemoScript(FOutDir, True);
  try
    StartOps(ops, True);
  finally
    ops.Free;
  end;
end;

procedure TfrmMain.AppendLog(const S: string);
begin
  mmoLog.Lines.Add(FormatDateTime('hh:nn:ss ', Now) + S);
  if mmoLog.Lines.Count > 400 then
    mmoLog.Lines.Delete(0);
end;

function TfrmMain.DemoScript(const AOutDir: string; AWithShutdown: Boolean): TStringList;
var
  dir: string;
begin
  Result := TStringList.Create;
  dir := IncludeTrailingPathDelimiter(AOutDir);
  Result.Add('info');
  Result.Add('state');
  Result.Add('addtrack:video:V1');
  Result.Add('addtrack:audio:A1');
  Result.Add('append:0:' + dir + 'clipA.mp4');
  Result.Add('append:0:' + dir + 'clipB.mp4');
  Result.Add('append:1:' + dir + 'clipA.mp4');
  Result.Add('split:last:45');
  Result.Add('save:' + dir + 'demo_out.mlt');
  Result.Add('export:' + dir + 'demo_out.mp4');
  if AWithShutdown then
    Result.Add('shutdown');
end;

procedure TfrmMain.EnableActions(AEnabled: Boolean);
begin
  btnDemo.Enabled := AEnabled;
  btnInfo.Enabled := AEnabled;
  btnState.Enabled := AEnabled;
  btnAddVideo.Enabled := AEnabled;
  btnAddAudio.Enabled := AEnabled;
  btnAppendA.Enabled := AEnabled;
  btnAppendB.Enabled := AEnabled;
  btnSplit.Enabled := AEnabled;
  btnSave.Enabled := AEnabled;
  btnExport.Enabled := AEnabled;
  btnShutdown.Enabled := AEnabled;
end;

procedure TfrmMain.StartOps(AOps: TStringList; AAutoClose: Boolean);
begin
  if FWorker <> nil then
  begin
    AppendLog('上一个任务还在执行，请稍候。');
    Exit;
  end;
  FAutoClose := AAutoClose;
  EnableActions(False);
  FWorker := TShotcutWorker.Create(FClient, AOps, FOutDir);
  AppendLog('开始执行 ' + IntToStr(AOps.Count) + ' 个操作...');
end;

procedure TfrmMain.FinishWorkerIfDone;
var
  i: Integer;
  allOk: Boolean;
  logPath: string;
begin
  if (FWorker = nil) or (not FWorker.Finished) then
    Exit;
  FWorker.WaitFor;
  allOk := FWorker.AllOk;
  for i := 0 to FWorker.Results.Count - 1 do
    mmoLog.Lines.Add(FWorker.Results[i]);
  if not allOk then
    AppendLog('任务结束：存在失败步骤 — ' + FWorker.ErrorText)
  else
    AppendLog('任务结束：全部成功。');
  if FClient.Connected then
  begin
    if FClient.ServicePublished then
      lblStatus.Caption := '状态：已连接，服务在线'
    else
      lblStatus.Caption := '状态：已连接';
  end;
  FreeAndNil(FWorker);
  EnableActions(True);
  if FAutoClose then
  begin
    { Write selftest log file and close. }
    logPath := FSelftestLog;
    if logPath = '' then
      logPath := IncludeTrailingPathDelimiter(FOutDir) + 'selftest.log';
    mmoLog.Lines.Add('');
    if allOk and not FSelftestFailed then
      mmoLog.Lines.Add('SELFTEST_RESULT=PASS')
    else
      mmoLog.Lines.Add('SELFTEST_RESULT=FAIL');
    mmoLog.Lines.SaveToFile(logPath);
    FAutoClose := False;
    Close;
  end;
end;

procedure TfrmMain.tmrSyncTimer(Sender: TObject);
begin
  if FClient <> nil then
  begin
    if FClient.Connected then
    begin
      FClient.Sync;
      if FClient.ServicePublished and (Pos('在线', lblStatus.Caption) = 0) then
        lblStatus.Caption := '状态：已连接，服务在线';
    end;
  end;
  FinishWorkerIfDone;
end;

procedure TfrmMain.btnConnectClick(Sender: TObject);
var
  ep: string;
begin
  if FClient.Connected then
  begin
    AppendLog('已经连接：' + FClient.Endpoint);
    Exit;
  end;
  ep := Trim(edtEndpoint.Text);
  if ep = '' then
    ep := SHOTCUT_LF_DEFAULT_ENDPOINT;
  FClient.Free;
  FClient := TShotcutLFClient.Create(ep);
  if FClient.Connect then
  begin
    AppendLog('已连接端点 ' + ep + '，正在等待服务发布 API...');
    lblStatus.Caption := '状态：已连接（等待服务）';
  end
  else
  begin
    AppendLog('连接失败：' + FClient.LastError);
    lblStatus.Caption := '状态：未连接';
  end;
end;

procedure TfrmMain.btnDisconnectClick(Sender: TObject);
begin
  FClient.Disconnect;
  lblStatus.Caption := '状态：未连接';
  AppendLog('已断开 LingoFuse 客户端。');
end;

procedure TfrmMain.btnShutdownClick(Sender: TObject);
var
  ops: TStringList;
begin
  ops := TStringList.Create;
  try
    ops.Add('shutdown');
    StartOps(ops, False);
  finally
    ops.Free;
  end;
end;

procedure TfrmMain.btnDemoClick(Sender: TObject);
var
  ops: TStringList;
begin
  ops := DemoScript(FOutDir, False);
  try
    StartOps(ops, False);
  finally
    ops.Free;
  end;
end;

procedure TfrmMain.btnInfoClick(Sender: TObject);
var
  ops: TStringList;
begin
  ops := TStringList.Create;
  try
    ops.Add('info');
    StartOps(ops, False);
  finally
    ops.Free;
  end;
end;

procedure TfrmMain.btnStateClick(Sender: TObject);
var
  ops: TStringList;
begin
  ops := TStringList.Create;
  try
    ops.Add('state');
    StartOps(ops, False);
  finally
    ops.Free;
  end;
end;

procedure TfrmMain.btnAddVideoClick(Sender: TObject);
var
  ops: TStringList;
begin
  ops := TStringList.Create;
  try
    ops.Add('addtrack:video:V1');
    StartOps(ops, False);
  finally
    ops.Free;
  end;
end;

procedure TfrmMain.btnAddAudioClick(Sender: TObject);
var
  ops: TStringList;
begin
  ops := TStringList.Create;
  try
    ops.Add('addtrack:audio:A1');
    StartOps(ops, False);
  finally
    ops.Free;
  end;
end;

procedure TfrmMain.btnAppendAClick(Sender: TObject);
var
  ops: TStringList;
begin
  ops := TStringList.Create;
  try
    ops.Add('append:0:' + IncludeTrailingPathDelimiter(FOutDir) + 'clipA.mp4');
    StartOps(ops, False);
  finally
    ops.Free;
  end;
end;

procedure TfrmMain.btnAppendBClick(Sender: TObject);
var
  ops: TStringList;
begin
  ops := TStringList.Create;
  try
    ops.Add('append:0:' + IncludeTrailingPathDelimiter(FOutDir) + 'clipB.mp4');
    StartOps(ops, False);
  finally
    ops.Free;
  end;
end;

procedure TfrmMain.btnSplitClick(Sender: TObject);
var
  ops: TStringList;
begin
  ops := TStringList.Create;
  try
    ops.Add('split:last:45');
    StartOps(ops, False);
  finally
    ops.Free;
  end;
end;

procedure TfrmMain.btnSaveClick(Sender: TObject);
var
  ops: TStringList;
begin
  ops := TStringList.Create;
  try
    ops.Add('save:' + IncludeTrailingPathDelimiter(FOutDir) + 'demo_out.mlt');
    StartOps(ops, False);
  finally
    ops.Free;
  end;
end;

procedure TfrmMain.btnExportClick(Sender: TObject);
var
  ops: TStringList;
begin
  ops := TStringList.Create;
  try
    ops.Add('export:' + IncludeTrailingPathDelimiter(FOutDir) + 'demo_out.mp4');
    StartOps(ops, False);
  finally
    ops.Free;
  end;
end;

end.
