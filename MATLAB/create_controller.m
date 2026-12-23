function create_controller
% One-time model creation. Future builds use the saved SLX.
m = 'ain_controller';
assert(~bdIsLoaded(m) && ~isfile([m '.slx']), 'Model already exists');
new_system(m);
set_param(m,'SystemTargetFile','ert.tlc','GenCodeOnly','on', ...
    'SolverType','Fixed-step','Solver','FixedStepDiscrete','FixedStep','Ts', ...
    'StopTime','0.06','DefaultParameterBehavior','Inlined', ...
    'GenerateSampleERTMain','off','ReturnWorkspaceOutputs','on', ...
    'SaveOutput','on','SaveFormat','Dataset');
ws = get_param(m,'ModelWorkspace');
assignin(ws,'Ts',0.001);
add_block('simulink/Sources/In1',[m '/fHz'],'Position',[45 68 75 82]);
add_block('simulink/Sources/In1',[m '/m'],'Position',[45 123 75 137]);
add_block('simulink/Sources/Constant',[m '/SampleTime'],'Value','Ts','Position',[35 169 85 201]);
b = [m '/SPWM'];
add_block('simulink/User-Defined Functions/MATLAB Function',b,'Position',[175 45 370 215]);
c = find(sfroot,'-isa','Stateflow.EMChart','Path',b);
c.Script = strjoin({
'function [dA,dB,dC] = spwm(fHz,m,Ts)'
'% Phase in turns, output duty in [0,1].'
'persistent phase'
'if isempty(phase)'
'    phase = 0;'
'end'
'angle = 2*pi*phase;'
'a = 0.5*min(max(m,0),1);'
'dA = 0.5 + a*sin(angle);'
'dB = 0.5 + a*sin(angle - 2*pi/3);'
'dC = 0.5 + a*sin(angle + 2*pi/3);'
'phase = phase + Ts*min(max(fHz,0),50);'
'if phase >= 1'
'    phase = phase - 1;'
'end'
'end'},newline);
inputs = {'fHz','m','SampleTime'};
for k=1:3
    name = ['d' char(64+k)];
    y = 75+55*(k-1);
    add_block('simulink/Sinks/Out1',[m '/' name],'Position',[470 y-7 500 y+7]);
    add_line(m,[inputs{k} '/1'],sprintf('SPWM/%d',k),'autorouting','on');
    add_line(m,sprintf('SPWM/%d',k),[name '/1'],'autorouting','on');
end
save_system(m);
end
