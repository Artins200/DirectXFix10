; DirectXFix10 Inno Setup script (Inno Setup 6.x).
; Build package\x86\d3d11.dll and package\x64\d3d11.dll before compiling.
[Setup]
AppId=DirectXFix10-D3D11-Shim
AppName=DirectXFix10
AppVersion=0.1.0
AppPublisher=DirectXFix10 contributors
DefaultDirName={pf}\DirectXFix10
DefaultGroupName=DirectXFix10
DisableProgramGroupPage=yes
PrivilegesRequired=admin
ArchitecturesInstallIn64BitMode=x64compatible
OutputDir=..\release
OutputBaseFilename=dxfix-setup
Compression=lzma/max
SolidCompression=yes
WizardStyle=modern
VersionInfoVersion=0.1.0.0
VersionInfoDescription=DirectX 11 compatibility shim and runtime installer
VersionInfoCopyright=DirectXFix10 contributors
UninstallDisplayName=DirectXFix10

[Languages]
Name: "ru"; MessagesFile: "compiler:Languages\Russian.isl"

[Tasks]
Name: "installdirectx"; Description: "Установить офлайн-пакет DirectX End-User Runtime (June 2010; без повторной загрузки)"; GroupDescription: "Дополнительно:"
Name: "fixregistry"; Description: "Создать резервную копию ключей DirectX в реестре (без изменения значений)"; GroupDescription: "Дополнительно:"; Flags: unchecked
Name: "reboot"; Description: "Перезагрузить компьютер после установки"; GroupDescription: "Дополнительно:"; Flags: restart

[Files]
; Extracted only for PrepareToInstall; do not leave a second copy in {app}.
Source: "install-runtime.ps1"; DestDir: "{tmp}"; Flags: dontcopy noencryption
Source: "package\x64\d3d11.dll"; DestDir: "{app}\x64"; Flags: ignoreversion
Source: "package\x86\d3d11.dll"; DestDir: "{app}\x86"; Flags: ignoreversion
Source: "dxfix11.ini"; DestDir: "{app}"; Flags: onlyifdoesntexist uninsneveruninstall
Source: "README-shim.txt"; DestDir: "{app}"; Flags: isreadme
Source: "deploy-shim.cmd"; DestDir: "{app}"; Flags: ignoreversion
Source: "deploy-shim.ps1"; DestDir: "{app}"; Flags: ignoreversion
Source: "fix-directx-registry.ps1"; DestDir: "{app}"; Flags: ignoreversion

[Run]
Filename: "powershell.exe"; Parameters: "-NoProfile -ExecutionPolicy Bypass -File ""{app}\fix-directx-registry.ps1"""; StatusMsg: "Создание резервной копии реестра DirectX..."; Flags: postinstall runascurrentuser; Check: WizardIsTaskSelected('fixregistry')

[Code]
function PrepareToInstall(var NeedsRestart: Boolean): String;
var
  ResultCode: Integer;
  ScriptPath: String;
  PowerShellPath: String;
  LogPath: String;
  LogContents: AnsiString;
begin
  Result := '';
  if WizardIsTaskSelected('installdirectx') then
  begin
    ExtractTemporaryFile('install-runtime.ps1');
    ScriptPath := ExpandConstant('{tmp}\install-runtime.ps1');
    PowerShellPath := ExpandConstant('{sys}\WindowsPowerShell\v1.0\powershell.exe');
    LogPath := ExpandConstant('{tmp}\directx-install.log');
    WizardForm.PreparingLabel.Caption := 'Установка офлайн-пакета DirectX End-User Runtime...';
    WizardForm.PreparingLabel.Visible := True;
    try
      if not Exec(PowerShellPath,
          '-NoProfile -ExecutionPolicy Bypass -File "' + ScriptPath +
          '" -LogFile "' + LogPath + '"',
          '', SW_SHOW, ewWaitUntilTerminated, ResultCode) then
      begin
        Result := 'Не удалось запустить установку DirectX.';
        if LoadStringFromFile(LogPath, LogContents) then
          Result := Result + #13#10 + String(LogContents);
      end
      else if ResultCode <> 0 then
      begin
        Result := 'Установка DirectX завершилась с кодом ' + IntToStr(ResultCode) + '.';
        if LoadStringFromFile(LogPath, LogContents) then
          Result := Result + #13#10 + String(LogContents);
      end;
    finally
      WizardForm.PreparingLabel.Caption := '';
      WizardForm.PreparingLabel.Visible := False;
    end;
  end;
  if Result <> '' then
    Log(Result);
end;
