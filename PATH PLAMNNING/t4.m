pic = imread("/MATLAB Drive/PATH PLAMNNING/Screenshot 2025-09-08 182959.png");
grayPic = rgb2gray(pic);        
imagemask = grayPic < 100;      
imageresize = imresize(imagemask, [520, 520]);

% Create map
mymap_original = binaryOccupancyMap(5.2, 5.2, 100);
setOccupancy(mymap_original, imageresize);

% Inflate map
inflateAmount = 0.060;
mymap_inflated = copy(mymap_original);
inflate(mymap_inflated, inflateAmount);

figure;
show(mymap_inflated); 
title("Inflated Occupancy Map");

% PRM initialization
prm = mobileRobotPRM;
prm.Map = mymap_inflated;
prm.ConnectionDistance = 80;
prm.NumNodes = 50;      % Initial nodes

% User selects start and goal
disp('Click START point');
startlocal = ginput(1);
disp('Click GOAL point');
endlocal = ginput(1);

% Start timer
tic;

path = findpath(prm, startlocal, endlocal);

% Keep increasing nodes until path is found
while isempty(path)
    prm.NumNodes = prm.NumNodes + 40;
    update(prm);

    fprintf("Trying with %d nodes...\n", prm.NumNodes);

    path = findpath(prm, startlocal, endlocal);

    show(prm);
    pause(0.5);
end

% Stop timer
totalTime = toc;

% Results
fprintf("\n=== Path Found! ===\n");
fprintf("Total Nodes Used: %d\n", prm.NumNodes);
fprintf("Total Time Taken: %.4f seconds\n", totalTime);

% Plot final path
figure;
show(mymap_original); hold on;
plot(path(:,1), path(:,2), 'r-', 'LineWidth', 2);
plot(startlocal(1), startlocal(2), 'go', 'MarkerSize', 6, 'LineWidth', 2);
plot(endlocal(1), endlocal(2), 'bo', 'MarkerSize', 6, 'LineWidth', 2);
title("Final Path on Original Map");
hold off;
