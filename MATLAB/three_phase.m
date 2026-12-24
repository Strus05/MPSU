function three_phase(action)
% THREE_PHASE builds the Wi-Fi firmware. THREE_PHASE('flash') also offers upload.
arguments
    action (1,1) string = "build"
end
assert(any(action == ["build","flash"]), "Use three_phase or three_phase('flash').");
root = fileparts(mfilename('fullpath'));
generate_controller;
script = fullfile(root,'..','Firmware','FlashThreePhase.cmd');
build = tempname;
mkdir(build);
cleanup = onCleanup(@() rmdir(build,'s'));
status = system(sprintf('call "%s" --build-only "%s"',script,build),'-echo');
assert(status == 0,'ESP32 build failed. See the log above.');
image = fullfile(build,'EspThreePhase.ino.bin');
assert(isfile(image),'Missing ESP32 application image.');
if action == "build"
    return
end

tool = fullfile(getenv('ProgramData'),'MATLAB','SupportPackages','R2025b', ...
    'aCLI','data','packages','esp32','tools','esptool_py','4.5.1','esptool.exe');
assert(isfile(tool),'Missing esptool at %s',tool);
disp('Use USB only, disconnect the bridge and free GPIO25-27. Close COM4 monitors.');
disp('Hold BOOT, tap EN, release BOOT.');
reply = input('Write EspThreePhase to COM4? [y/N] ','s');
if ~strcmpi(strtrim(reply),'y')
    disp('Upload cancelled.');
    return
end
cmd = sprintf(['"%s" --chip esp32 --port COM4 --baud 115200 --before no_reset ' ...
    '--after hard_reset --connect-attempts 3 write_flash 0x10000 "%s"'],tool,image);
status = system(cmd,'-echo');
assert(status == 0,'Upload failed. Check COM4 and BOOT/EN.');
disp('Connect to MPSU-Scope and open http://192.168.4.1/');
end
