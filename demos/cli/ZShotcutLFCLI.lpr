program ZShotcutLFCLI;
{$IFDEF FPC}
{$MODE DELPHI}
{$ENDIF}
uses
  SysUtils, Z.Shotcut.LF.Client;

var
  C: TShotcutLFClient;
  ep, outDir, clipA, clipB: string;
  resp, clipId: string;
  ok: Boolean;

procedure Log(const s: string);
begin
  WriteLn(s);
  Flush(Output);
end;

procedure Step(const name: string; success: Boolean; const r: string);
begin
  if not success then
  begin
    Log('[FAIL] ' + name + ': ' + C.LastError);
    Halt(2);
  end;
  if Length(r) > 300 then
    Log('[' + name + '] ' + Copy(r, 1, 300) + '...')
  else
    Log('[' + name + '] ' + r);
end;

begin
  if ParamCount >= 1 then ep := ParamStr(1) else ep := SHOTCUT_LF_DEFAULT_ENDPOINT;
  if ParamCount >= 2 then outDir := ParamStr(2)
  else outDir := ExtractFilePath(ParamStr(0));
  clipA := IncludeTrailingPathDelimiter(outDir) + 'clipA.mp4';
  clipB := IncludeTrailingPathDelimiter(outDir) + 'clipB.mp4';
  ForceDirectories(outDir);

  C := TShotcutLFClient.Create(ep);
  try
    if not C.Connect then
    begin
      Log('[FAIL] connect: ' + C.LastError);
      Halt(1);
    end;
    Log('[ok] connect ' + C.Endpoint);
    if not C.WaitForService(30000) then
    begin
      Log('[FAIL] service Shotcut not reachable on ' + ep);
      Halt(1);
    end;
    if (ParamCount >= 3) and SameText(ParamStr(3), 'edit') then
    begin
      Log('[edit] opening embedded editor; confirm in the Shotcut window');
      Step('edit', C.Edit('["' + ShotcutLFJsonEscape(clipA) + '","' +
        ShotcutLFJsonEscape(clipB) + '"]',
        IncludeTrailingPathDelimiter(outDir) + 'pascal_edit_out.mp4', resp, '',
        IncludeTrailingPathDelimiter(outDir) + 'pascal_edit.mlt', 0), resp);
      Log('CLI_EDIT_DONE');
    end;
    if not ((ParamCount >= 3) and SameText(ParamStr(3), 'edit')) then
    begin
    Step('info', C.Info(resp), resp);
    Step('state', C.State(resp), resp);
    Step('addTrack video', C.AddTrack('video', 'V1', resp), resp);
    Step('addTrack audio', C.AddTrack('audio', 'A1', resp), resp);
    Step('appendClip 0 A', C.AppendClip(0, clipA, resp), resp);
    clipId := ShotcutLFJsonString(resp, 'id');
    Step('appendClip 0 B', C.AppendClip(0, clipB, resp), resp);
    Step('appendClip 1 A', C.AppendClip(1, clipA, resp), resp);
    ok := (clipId <> '') and C.SplitClip(clipId, 45, resp);
    Step('splitClip', ok, resp);
    Step('save', C.SaveProject(IncludeTrailingPathDelimiter(outDir) + 'pascal_smoke.mlt', resp), resp);
    Step('export', C.ExportVideo(IncludeTrailingPathDelimiter(outDir) + 'pascal_smoke.mp4', resp, 'default', 180), resp);
    Log('CLI_SMOKE_DONE');
    end;
    C.ShutdownService(resp);
  finally
    C.Free;
  end;
end.
