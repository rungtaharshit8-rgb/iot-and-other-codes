%
clear all
close all

%seed = 5354870
%seed = 44344241
seed = 123123745
rng(seed)
%% Generate some points

nrows = 1300;
ncols = 1300;

obstacle = false(nrows, ncols);

[x, y] = meshgrid (1:ncols, 1:nrows); % remember that x is corresponding to cols while y is corresponding to rows

%% Generate some obstacle (Reviewe the file CircularObstacle.m to understand this section)

obstacle (y<50 | y>1250 | x<50 | x>1250) = true; % rectangular obstacle
obstacle (y<650 & y>600 & x<200) = true; % rectangular obstacle
obstacle (y<650 & y>600 & x>1000) = true; % rectangular obstacle
obstacle (y<350 & y>300 & x>1000) = true; % rectangular obstacle
obstacle (y>950 & x>650 & x<700) = true; % rectangular obstacle
obstacle (y>950 & y<1000 & x>400 & x<700) = true; % rectangular obstacle
obstacle (y<650 & x>500 & x<550) = true; % rectangular obstacle
obstacle (y>600 & y<650 & x>500 & x<700) = true; % rectangular obstacle
obstacle (y<200 & x>350 & x<550) = true; % rectangular obstacle

figure;
imshow(~obstacle);

axis ([0 ncols 0 nrows]);
axis xy; % xy — Default direction. For axes in a 2-D view, the y-axis is vertical with values increasing from bottom to top.
         % if this line is commented, y axis start will be at the top and increases downward 
         % Ref: https://www.mathworks.com/help/matlab/ref/axis.html
axis on;

xlabel ('x axis');
ylabel ('y axis');

title ('PRM Created Map (graph)');
grid on