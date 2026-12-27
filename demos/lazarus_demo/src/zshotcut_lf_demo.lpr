program zshotcut_lf_demo;

{$mode objfpc}{$H+}

uses
  Interfaces, Forms, mainform;
{$R *.res}

begin
  RequireDerivedFormResource := True;
  Application.Scaled := True;
  Application.Title := 'Z-Shotcut-LF Pascal Demo';
  Application.Initialize;
  Application.CreateForm(TfrmMain, frmMain);
  Application.Run;
end.
