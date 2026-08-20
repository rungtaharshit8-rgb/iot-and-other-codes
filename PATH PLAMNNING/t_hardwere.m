clear 
clc 
close all

ENA = 'D1';
N1 ='D2';
N2 = 'D3';
N3 ='D4';
N4 = 'D5';
ENB ='D6';
deltaT_blink=0.5;
ledPin='D13';
port='COM5';
board = 'Uno';

a = arduino(port,board);


for k=1:10
    a.writeDigitalPin(ledPin,0);
    pause(1);

    diap(k)
    a.writeDigitalPin(ledPin,1);
    pause(deltaT_blink/2);
end

