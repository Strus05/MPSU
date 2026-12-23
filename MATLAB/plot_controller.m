function [t,d] = plot_controller(fHz,m)
% Preview 3 SPWM duty ratios using the current model in Simulink.
if nargin<1, fHz=50; end
if nargin<2, m=0.6; end
validateattributes(fHz,{'double'},{'scalar','real','>=',1,'<=',50});
validateattributes(m,{'double'},{'scalar','real','>=',0,'<=',1});
model='ain_controller';
load_system(model);
ws=get_param(model,'ModelWorkspace');
Ts=getVariable(ws,'Ts');
t=(0:ceil(3/fHz/Ts))'*Ts;
in=Simulink.SimulationInput(model);
in=in.setModelParameter('StopTime',num2str(t(end),16));
in=in.setExternalInput([t fHz+0*t m+0*t]);
out=sim(in);
d=zeros(numel(t),3);
for k=1:3
    d(:,k)=out.yout{k}.Values.Data(:);
end
if nargout==0
    figure('Name','Simulink SPWM');
    stairs(t*1000,d,'LineWidth',1.4);
    ylim([0 1]); grid on
    xlabel('Time (ms)'); ylabel('Duty ratio');
    legend('dA','dB','dC','Location','best');
    title(sprintf('SPWM | %g Hz | m = %g',fHz,m));
end
end
