pic = imread("/MATLAB Drive/PATH PLAMNNING/Screenshot 2025-09-08 182959.png");
grayPic1 = rgb2gray(pic);
imagemask1 = grayPic1 < 100;
imageresize1 = imresize(imagemask1, [520, 520]);

% Convert to occupancy grid
mymap = binaryOccupancyMap(5.2, 5.2, 100);

setOccupancy(mymap, imageresize1);
inflate(mymap, 0.05);     % keep narrow channels

grayPic2 = rgb2gray(pic);
imagemask2 = grayPic2< 100;
imageresize2 = imresize(imagemask2, [520, 520]);
uninflated_map = binaryOccupancyMap(5.2, 5.2, 100);
setOccupancy(uninflated_map, imageresize2);
 show(uninflated_map);


prm = mobileRobotPRM;
prm.Map = mymap;

prm.NumNodes = 150;           % Start with fewer nodes
prm.ConnectionDistance = 2.0; % Safe small connection distance

% Use Halton sequence (more uniform than random)


show(prm);
title("Initial PRM");


%% ==============================================================
%   Click Start & Goal
% ==============================================================

disp("Click START point");
startlocal = ginput(1);

disp("Click GOAL point");
endlocal = ginput(1);


%% ==============================================================
%   Find path with auto-optimization loop
% ==============================================================

path = findpath(prm, startlocal, endlocal);

iteration = 0;
maxIter = 20;

while isempty(path) && iteration < maxIter
    
    iteration = iteration + 1;
    fprintf("Iteration %d: growing the PRM...\n", iteration);
    
    prm.NumNodes = prm.NumNodes + 100;        % add more samples
    prm.ConnectionDistance = min(prm.ConnectionDistance + 0.5, 5.0); % expand radius
    
    update(prm);
    
    path = findpath(prm, startlocal, endlocal);
    
 
    title(sprintf("PRM Expanding... Iteration %d", iteration));
    drawnow;
end

figure; show(prm); hold on;

plot(path(:,1), path(:,2), 'r-', 'LineWidth', 3);
plot(startlocal(1), startlocal(2), 'go', "MarkerSize", 12, "LineWidth", 3);
plot(endlocal(1),   endlocal(2),   'ro', "MarkerSize", 12, "LineWidth", 3);

title("Optimized PRM Path Found");
hold off;

show(prm.Map)
