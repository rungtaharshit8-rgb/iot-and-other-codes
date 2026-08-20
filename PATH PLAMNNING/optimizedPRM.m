%% ================================================================
%                OPTIMIZED PRM WITH SAFE DISTANCE
% ================================================================

clc; clear; close all;

%% --- Load Original Map (NO BUFFER) ---
pic = imread("/MATLAB Drive/PATH PLAMNNING/Screenshot 2025-09-08 182959.png");
grayPic = rgb2gray(pic);
imagemask = grayPic < 100;                 % obstacles = 1

origMap = imresize(imagemask, [520, 520]); % final original map (pixels)

%% --- Create Safe Distance (6 pixels) Inflated Map ---
safetyDist = 6;
se = strel('disk', safetyDist);
inflatedMap = imdilate(origMap, se);       % inflate obstacles

%% --- PRM MAP (world coordinates: 0–5.2 m) ---
resolution = 100;  % 100 pixels per meter
mymap = binaryOccupancyMap(5.2, 5.2, resolution);
setOccupancy(mymap, inflatedMap);

%% --- PRM SETUP ---
prm = mobileRobotPRM;
prm.ConnectionDistance = 0.5;   % in meters
prm.Map = mymap;

%% --- Show Original Map to User (No Buffer) ---
figure; imshow(origMap);
title("Original Map (NO buffer) - Click Start & End");
hold on;

disp('Click Start Point on Original Image...');
start_pix = ginput(1);

disp('Click End Point on Original Image...');
end_pix = ginput(1);

%% --- Convert pixel → world coordinates ---
startWorld = start_pix / resolution;  
endWorld   = end_pix   / resolution;

%% --- PRM Path Creation ---
path = findpath(prm, startWorld, endWorld);

while isempty(path)
    prm.NumNodes = prm.NumNodes + 40;
    update(prm);
    path = findpath(prm, startWorld, endWorld);
end

%% --- Convert world → pixel for plotting ---
path_pix = path * resolution;

%% --- Plot path on ORIGINAL MAP ---
figure; imshow(origMap); hold on;
title("Final PRM Path (Plotted on Original Map)");

plot(path_pix(:,1), path_pix(:,2), 'r-', 'LineWidth', 2); % PRM path
plot(start_pix(1), start_pix(2), 'go', 'MarkerSize', 10, 'LineWidth', 2);
plot(end_pix(1), end_pix(2), 'ro', 'MarkerSize', 10, 'LineWidth', 2);

hold off;

