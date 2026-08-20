pic = imread("/MATLAB Drive/PATH PLAMNNING/Screenshot 2025-09-08 182959.png");
if size(pic,3) == 3
    grayPic = rgb2gray(pic);
else
    grayPic = pic;
end
imagemask = grayPic < 100;               % obstacles = dark regions
imageresize = imresize(imagemask, [520, 520]);

obstacles = imageresize;                
[H, W] = size(obstacles);

%% --- Visualize map ---
figure; imshow(~obstacles);  hold on;



%% --- Number of random points ---
numPoints = 1000;
freePixels = find(obstacles == 0);
idx = freePixels(randi(numel(freePixels), numPoints, 1));
[rows, cols] = ind2sub([H W], idx);
randomPoints = [rows cols];

%% --- Plot random points ---
%%plot(randomPoints(:,2), randomPoints(:,1), 'r.', 'MarkerSize', 12);

safetyDist = 6;
distToObs = bwdist(obstacles);
freePoints      = [];
adjacentPoints  = [];
obstaclePoints  = [];
 
for i = 1:size(randomPoints,1)
    
    r = randomPoints(i,1);
    c = randomPoints(i,2);
    
    d = distToObs(r,c);   
    if obstacles(r,c) == 1
        obstaclePoints = [obstaclePoints; r c];

    elseif d <= safetyDist
        adjacentPoints = [adjacentPoints; r c];
    else
        freePoints = [freePoints; r c];
    end
end

if ~isempty(freePoints)  
    plot(freePoints(:,2), freePoints(:,1), 'g.', 'MarkerSize', 14);
end


connectionRadius = 50;     
safetyDist = 6;         
freePts = freePoints;     
N = size(freePts, 1);
edges = [];   

for i = 1:N
    p1 = freePts(i, :);  
    d = sqrt(sum((freePts - p1).^2, 2));
    neighbors = find(d > 0 & d <= connectionRadius);

    for j = neighbors'
        p2 = freePts(j, :);
        safe = true;
        numSteps = max(ceil(d(j)), 2);
        t = linspace(0, 1, numSteps);

        rr = round(p1(1) + (p2(1) - p1(1)) * t);   
        cc = round(p1(2) + (p2(2) - p1(2)) * t);   

        for k = 1:numSteps
            r = rr(k);
            c = cc(k);

            if obstacles(r, c) == 1
                safe = false;
                break;
            end
            if distToObs(r, c) <= safetyDist
                safe = false;
                break;
            end
        end
        if safe
            edges = [edges; p1(2) p1(1) p2(2) p2(1)];
        end
    end
end
for k = 1:size(edges,1)
    plot([edges(k,1) edges(k,3)], [edges(k,2) edges(k,4)], 'c-', 'LineWidth', 1);
end

function safe = checkSafeLine(p1,p2,map,distToObs,safetyDist)
% p1, p2 are [row col]

d = norm(p1 - p2);
steps = max(ceil(d),2);
t = linspace(0,1,steps);

rr = round(p1(1) + (p2(1) - p1(1))*t);
cc = round(p1(2) + (p2(2) - p1(2))*t);

safe = true;

for k = 1:steps
    r = rr(k);  c = cc(k);

    % collision with obstacle?
    if map(r,c) == 1
        safe = false; return;
    end

    % too close to obstacle?
    if distToObs(r,c) <= safetyDist
        safe = false; return;
    end
end
end
%%
disp("Click START point");
[startX, startY] = ginput(1);

disp("Click GOAL point");
[goalX, goalY] = ginput(1);

startPt = round([startY startX]);
goalPt  = round([goalY goalX]);
freePts = [freePts; startPt; goalPt];
startIdx = size(freePts,1) - 1;
goalIdx  = size(freePts,1);
N = size(freePts,1);
G = sparse(N,N);
for k = 1:size(edges,1)
    x1 = edges(k,1);  y1 = edges(k,2);
    x2 = edges(k,3);  y2 = edges(k,4);

    i = find(freePts(:,1)==y1 & freePts(:,2)==x1, 1);
    j = find(freePts(:,1)==y2 & freePts(:,2)==x2, 1);

    if ~isempty(i) && ~isempty(j)
        w = sqrt((x1-x2)^2 + (y1-y2)^2);
        G(i,j) = w;
        G(j,i) = w;
    end
end