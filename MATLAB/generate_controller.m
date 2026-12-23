function generate_controller
root = fileparts(mfilename('fullpath'));
old = cd(root);
restore = onCleanup(@() cd(old));
m='ain_controller';
load_system(m);
assert(strcmp(get_param(m,'Dirty'),'off'),'Save the model before building');
ws=get_param(m,'ModelWorkspace');
Ts=getVariable(ws,'Ts');
assert(Ts==0.001 && strcmp(get_param(m,'FixedStep'),'Ts'),'Expected Ts = 1 ms');
t=(0:Ts:0.06)';
for pair=[50 0.6; 10 0; 25 0.9]'
    f=pair(1); a=pair(2);
    in=Simulink.SimulationInput(m);
    in=in.setExternalInput([t f+0*t a+0*t]);
    out=sim(in);
    expected=0.5+0.5*a*sin(2*pi*f*t+[0 -2*pi/3 2*pi/3]);
    for j=1:3
        y=out.yout{j}.Values;
        assert(numel(y.Time)==numel(t) && max(abs(y.Time(:)-t))<1e-10);
        assert(max(abs(y.Data(:)-expected(:,j)))<1e-10);
    end
    fprintf('PASS f=%g m=%g, %d samples x 3\n',f,a,numel(t));
end
slbuild(m);
src=RTW.getBuildDir(m);
dst=fullfile(root,'..','Firmware','EspController','src','generated');
if ~isfolder(dst), mkdir(dst); end
for ext=["*.c" "*.h"]
    files=dir(fullfile(src.BuildDirectory,ext));
    for k=1:numel(files)
        copyfile(fullfile(files(k).folder,files(k).name),dst);
    end
end
disp(dst)
end
