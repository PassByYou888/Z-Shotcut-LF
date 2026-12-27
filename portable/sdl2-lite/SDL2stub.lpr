{ Minimal SDL2 ABI compatibility layer for Z-Shotcut-LF portable melt.exe.
  License: GPL-3.0-or-later (same as Z-Shotcut-LF).

  On Windows, MLT's melt.exe imports a small set of SDL2 symbols. The portable
  package ships this lightweight DLL instead of the full SDL2 runtime so that
  command-line export works even on hosts where loading full SDL2 blocks during
  DLL attach. Shotcut's GUI does not import SDL2. }

library SDL2stub;

uses Windows;

function PtrToStr(p: PAnsiChar): AnsiString;
begin
  Result := '';
  if p = nil then Exit;
  while p[Length(Result)] <> #0 do Result := Result + p[Length(Result)];
end;

function SDL_PollEvent(Event: Pointer): LongInt; cdecl;
begin
  Result := 0;
end;

procedure SDL_SetMainReady; cdecl;
begin
end;

function SDL_ShowSimpleMessageBox(flags: LongWord; title, message: PAnsiChar; window: Pointer): LongInt; cdecl;
begin
  Result := 0;
end;

procedure SDL_free(mem: Pointer); cdecl;
begin
  if mem <> nil then HeapFree(GetProcessHeap(), 0, mem);
end;

function AllocZero(sz: NativeUInt): Pointer;
begin
  Result := HeapAlloc(GetProcessHeap(), 8 {HEAP_ZERO_MEMORY}, sz);
end;

function StartsWithCI(const s, prefix: AnsiString): Boolean;
var i: Integer;
begin
  Result := Length(s) >= Length(prefix);
  if not Result then Exit;
  for i := 1 to Length(prefix) do
    if UpCase(s[i]) <> UpCase(prefix[i]) then begin Result := False; Exit; end;
end;

{ melt.exe uses SDL_iconv_string to convert the Windows UTF-16 command line to
  UTF-8. Returning nil here makes melt report "Out of memory - aborting". }
function SDL_iconv_string(tocode, fromcode: PAnsiChar; inbuf: PAnsiChar; inbytesleft: NativeUInt): Pointer; cdecl;
var
  toS, fromS: AnsiString;
  n, cnt, i: Integer;
  p: Pointer;
  src8: PAnsiChar;
  src16: PWideChar;
  b: PByte;
  dst16: PWideChar;
begin
  Result := nil;
  if (tocode = nil) or (inbuf = nil) then Exit;
  toS := PtrToStr(tocode);
  if fromcode = nil then fromS := '' else fromS := PtrToStr(fromcode);
  cnt := 0;
  if inbytesleft > 0 then begin
    if (inbytesleft mod SizeOf(WideChar)) = 0 then cnt := inbytesleft div SizeOf(WideChar)
    else cnt := Integer(inbytesleft);
  end;

  if StartsWithCI(toS, 'UTF-8') and (StartsWithCI(fromS, 'UTF-16') or (fromS = '')) then
  begin
    src16 := PWideChar(inbuf);
    if inbytesleft = 0 then begin
      cnt := 0;
      while src16[cnt] <> #0 do Inc(cnt);
    end;
    n := WideCharToMultiByte(CP_UTF8, 0, src16, cnt, nil, 0, nil, nil);
    if n < 0 then Exit;
    p := AllocZero(NativeUInt(n) + 1);
    if p = nil then Exit;
    if n > 0 then WideCharToMultiByte(CP_UTF8, 0, src16, cnt, p, n, nil, nil);
    PByte(p)[n] := 0;
    Result := p;
  end
  else if StartsWithCI(toS, 'UTF-16') and StartsWithCI(fromS, 'UTF-8') then
  begin
    src8 := inbuf;
    if inbytesleft = 0 then cnt := StrLen(src8) else cnt := Integer(inbytesleft);
    n := MultiByteToWideChar(CP_UTF8, 0, src8, cnt, nil, 0);
    if n < 0 then Exit;
    p := AllocZero((NativeUInt(n) + 1) * SizeOf(WideChar));
    if p = nil then Exit;
    dst16 := PWideChar(p);
    if n > 0 then MultiByteToWideChar(CP_UTF8, 0, src8, cnt, dst16, n);
    dst16[n] := #0;
    Result := p;
  end
  else
  begin
    { Fallback: raw byte copy. }
    if inbytesleft = 0 then begin
      if StartsWithCI(fromS, 'UTF-16') then begin
        b := PByte(inbuf);
        while (b[0] <> 0) or (b[1] <> 0) do Inc(b, 2);
        cnt := (b - PByte(inbuf));
      end else begin
        cnt := StrLen(PAnsiChar(inbuf));
      end;
    end else cnt := Integer(inbytesleft);
    p := AllocZero(NativeUInt(cnt) + 1);
    if p = nil then Exit;
    for i := 0 to cnt - 1 do PByte(p)[i] := PByte(inbuf)[i];
    PByte(p)[cnt] := 0;
    Result := p;
  end;
end;

function SDL_memcpy(dst, src: Pointer; len: NativeUInt): Pointer; cdecl;
var p, q: PByte; i: NativeUInt;
begin
  p := PByte(dst); q := PByte(src);
  if len > 0 then for i := 0 to len - 1 do p[i] := q[i];
  Result := dst;
end;

function SDL_strlen(s: PAnsiChar): NativeUInt; cdecl;
begin
  Result := 0;
  if s <> nil then while s[Result] <> #0 do Inc(Result);
end;

function SDL_wcslen(s: PWideChar): NativeUInt; cdecl;
begin
  Result := 0;
  if s <> nil then while s[Result] <> #0 do Inc(Result);
end;

exports
  SDL_PollEvent name 'SDL_PollEvent',
  SDL_SetMainReady name 'SDL_SetMainReady',
  SDL_ShowSimpleMessageBox name 'SDL_ShowSimpleMessageBox',
  SDL_free name 'SDL_free',
  SDL_iconv_string name 'SDL_iconv_string',
  SDL_memcpy name 'SDL_memcpy',
  SDL_strlen name 'SDL_strlen',
  SDL_wcslen name 'SDL_wcslen';

begin
end.