; SPDX-License-Identifier: GPL-3.0-or-later
; Instruments.iss - one small installer that lets a person tick the Tommy plug-ins they want, fetches each one's own installer
; from its latest GitHub release and runs it, quietly, with the same rights it was given itself. Made by installer\make.ps1 (Version,
; Output). It installs nothing of its own and leaves no uninstaller: each plug-in has its own in Windows' list of programs.

[Setup]
AppId={{B1859E5D-5E8A-41C9-9640-BA451C3954D1}
AppName=Tommy Instruments
AppVersion={#Version}
AppPublisher=Tommy Leonhardsen
AppPublisherURL=https://github.com/aweussom/TommyCommon
CreateAppDir=no
Uninstallable=no
DisableProgramGroupPage=yes
PrivilegesRequired=admin
PrivilegesRequiredOverridesAllowed=dialog commandline
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0.17763
OutputDir={#Output}
OutputBaseFilename=TommyInstruments-Setup
WizardStyle=modern

[Languages]
Name: "en"; MessagesFile: "compiler:Default.isl"
Name: "no"; MessagesFile: "compiler:Languages\Norwegian.isl"

[Types]
Name: "all"; Description: "Everything"
Name: "custom"; Description: "Let me choose"; Flags: iscustom

[Components]
Name: "TommyPiano"; Description: "TommyPiano: acoustic pianos (a large download, about 900 MB)"; Types: all
Name: "TommyEPiano"; Description: "TommyEPiano: Rhodes, Wurlitzer, Clavinet, FM pianos"; Types: all
Name: "TommyOrgan"; Description: "TommyOrgan: tonewheel and combo organs, with a rotary speaker"; Types: all
Name: "TommyLeslie"; Description: "TommyLeslie: the rotary speaker as an effect"; Types: all
Name: "TommyFX"; Description: "TommyFX: equalizer, compressor, modulation, delay, reverb"; Types: all
Name: "TommyMaster"; Description: "TommyMaster: the whole mix as loud as records, never above -1 dBTP"; Types: all
Name: "TommyRompler"; Description: "TommyRompler: a General MIDI sample player, for the arranger styles (about 450 MB)"; Types: all

[Code]
var
  Downloads: TDownloadWizardPage;

const
  Names = 'TommyPiano,TommyEPiano,TommyOrgan,TommyLeslie,TommyFX,TommyMaster,TommyRompler';

function Chosen(): TArrayOfString;
var
  all: TStringList;
  i, n: Integer;
begin
  all := TStringList.Create;
  all.CommaText := Names;
  SetArrayLength(Result, all.Count);
  n := 0;
  for i := 0 to all.Count - 1 do
    if WizardIsComponentSelected(all[i]) then
    begin
      Result[n] := all[i];
      n := n + 1;
    end;
  SetArrayLength(Result, n);
  all.Free;
end;

procedure InitializeWizard;
begin
  Downloads := CreateDownloadPage(SetupMessage(msgWizardPreparing), 'Fetching the chosen plug-ins from GitHub...', nil);
end;

function NextButtonClick(CurPageID: Integer): Boolean;
var
  list: TArrayOfString;
  i, code: Integer;
  rights: String;
begin
  Result := True;
  if CurPageID <> wpReady then
    Exit;
  list := Chosen();
  if GetArrayLength(list) = 0 then
  begin
    MsgBox('Nothing is chosen.', mbInformation, MB_OK);
    Result := False;
    Exit;
  end;
  Downloads.Clear;
  for i := 0 to GetArrayLength(list) - 1 do
    Downloads.Add('https://github.com/aweussom/' + list[i] + '/releases/latest/download/' + list[i] + '-Setup.exe', list[i] + '-Setup.exe', '');
  Downloads.Show;
  try
    try
      Downloads.Download;
    except
      SuppressibleMsgBox('A download failed: ' + GetExceptionMessage, mbCriticalError, MB_OK, IDOK);
      Result := False;
      Exit;
    end;
  finally
    Downloads.Hide;
  end;
  if IsAdminInstallMode then rights := '/ALLUSERS' else rights := '/CURRENTUSER';
  for i := 0 to GetArrayLength(list) - 1 do
  begin
    WizardForm.StatusLabel.Caption := 'Installing ' + list[i] + '...';
    if not Exec(ExpandConstant('{tmp}\') + list[i] + '-Setup.exe', '/VERYSILENT /SUPPRESSMSGBOXES /NORESTART ' + rights, '', SW_SHOW, ewWaitUntilTerminated, code) or (code <> 0) then
      SuppressibleMsgBox(list[i] + ' was not installed (code ' + IntToStr(code) + ').', mbError, MB_OK, IDOK);
  end;
end;
