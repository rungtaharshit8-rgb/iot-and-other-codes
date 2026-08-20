clc
clear
close all
L1 = 0.8;
L2 = 0.8;
hip1 = -0.3;
hip2 = 0.3;
hipY = 1;
t = linspace(0,10,200);
for i = 1:length(t)
      theta = 0.35*sin(t(i));
    knee = 0.45*sin(t(i)+pi/2);
    theta2 = 0.35*sin(t(i)+pi);
    knee2 = 0.45*sin(t(i)+pi+pi/2);
    x1 = hip1 + L1*sin(theta);
    y1 = hipY - L1*cos(theta);
    x2 = x1 + L2*sin(theta + knee);
    y2 = y1 - L2*cos(theta + knee);
    x1b = hip2 + L1*sin(theta2);
    y1b = hipY - L1*cos(theta2);
    x2b = x1b + L2*sin(theta2 + knee2);
    y2b = y1b - L2*cos(theta2 + knee2);
    plot([hip1 x1 x2],[hipY y1 y2],'b','LineWidth',4)
    hold on
    plot([hip2 x1b x2b],[hipY y1b y2b],'r','LineWidth',4)
    plot([hip1 hip2],[hipY hipY],'r','LineWidth',6)
    plot([-2 2],[0 0],'k--')
    axis([-2 2 -1.5 1.5])
    axis equal
    grid on
    title('Biped Walking Robot Simulation')
    hold off
    pause(0.05)
end