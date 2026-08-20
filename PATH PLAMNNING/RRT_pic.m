% RRT_from_image_fixed.m
clc; clear; close all;
tic

rng(123123745); % reproducibility

%% --- Load & preprocess image into a binary obstacle grid ---
pic = imread("/MATLAB Drive/PATH PLAMNNING/Screenshot 2025-09-08 182959.png");
if size(pic,3) == 3
    grayPic = rgb2gray(pic);
else
    grayPic = pic;
end

% Threshold (tune if needed). True = obstacle.
imagemask = grayPic < 100;          % dark regions become obstacles
imageresize = imresize(imagemask, [520, 520]);  % final occupancy grid resolution

% Create obstacle matrix (logical)
obstacles = imageresize;            % obstacles(row, col), size 520x520
[nrows, ncols] = size(obstacles);

% Visualize the free space
figure; imshow(~obstacles); axis xy; axis on; grid on; hold on;
xlabel('x'); ylabel('y'); title('Map (click start then goal)');

%% --- Map (numeric) for algorithm: 0 free, 1 obstacle, 2 tree ---
map = zeros(nrows, ncols);
map(obstacles) = 1;

%% Let user pick start and goal with mouse
disp('Click start point on the map (left click)');
[start_x, start_y] = ginput(1);
start_x = round(start_x); start_y = round(start_y);
% clamp to bounds
start_x = min(max(start_x,1), ncols);
start_y = min(max(start_y,1), nrows);

disp('Click goal point on the map (left click)');
[goal_x, goal_y] = ginput(1);
goal_x = round(goal_x); goal_y = round(goal_y);
goal_x = min(max(goal_x,1), ncols);
goal_y = min(max(goal_y,1), nrows);

% Check selected points not inside obstacle
if map(start_y,start_x) == 1 || map(goal_y,goal_x) == 1
    error('Start or goal is inside an obstacle. Choose different points.');
end

plot(start_x, start_y, 'b^','MarkerSize',10,'LineWidth',2);
plot(goal_x, goal_y, 'mv','MarkerSize',10,'LineWidth',2);

%% --- RRT parameters (tune these) ---
max_connect_length = 40;   % step length for steering (in pixels)
segments = 50;             % ray samples for collision checking
goal_found = false;
max_iterations = 100000;   % safety cap
goal_bias = 0.05;          % probability to sample the goal directly (helps convergence)

%% Tree storage
% map values: 0 free, 1 obstacle, 2 tree
start_idx = sub2ind(size(map), start_y, start_x);
goal_idx  = sub2ind(size(map), goal_y,  goal_x);

tree_connections = [start_idx, 0];   % rows: [node_idx, parent_idx], parent=0 => root
map(start_y, start_x) = 2;

% For speed, optionally track coordinates separately:
node_coords = [start_y, start_x];   % each row is [row, col] for that node index in tree_connections

%% Main loop
iter = 0;
while ~goal_found && iter < max_iterations
    iter = iter + 1;

    % Sample point (with small probability sample the goal)
    if rand() < goal_bias
        samp_x = goal_x;
        samp_y = goal_y;
    else
        samp_x = randi(ncols);
        samp_y = randi(nrows);
    end

    % skip if sample is obstacle or already marked tree
    if map(samp_y, samp_x) == 1 || map(samp_y, samp_x) == 2
        continue;
    end

    % Find nearest node (linear search; ok for moderate sizes)
    % Compute distances to all existing tree nodes
    diffs = node_coords - repmat([samp_y, samp_x], size(node_coords,1), 1);
    dists = sqrt(sum(diffs.^2,2));
    [minDist, minIdx] = min(dists);
    nearest = node_coords(minIdx,:);  % [row, col]

    % Steering: create a new point that is at most max_connect_length from nearest toward sample
    if minDist > max_connect_length
        direction = ([samp_y, samp_x] - nearest) / norm([samp_y, samp_x] - nearest);
        new_point = round(nearest + direction * max_connect_length);
    else
        new_point = [samp_y, samp_x];
    end

    new_row = min(max(new_point(1),1), nrows);
    new_col = min(max(new_point(2),1), ncols);

    % Skip if new_point is obstacle or already tree
    if map(new_row, new_col) == 1 || map(new_row, new_col) == 2
        continue;
    end

    % Check collision between nearest and new_point
    if via_obstacle(map, segments, [new_row, new_col], nearest)
        continue;
    end

    % Add new node to tree
    new_idx = sub2ind(size(map), new_row, new_col);
    parent_idx = tree_connections(minIdx,1); % node index of nearest
    tree_connections = [tree_connections; new_idx, parent_idx];
    node_coords = [node_coords; new_row, new_col];
    map(new_row, new_col) = 2;

    % Plot node and edge
    plot(new_col, new_row, 'r.'); 
    [prow,pcol] = ind2sub(size(map), parent_idx);
    line([pcol, new_col], [prow, new_row], 'Color','r');

    % Check if we can connect to goal directly
    if ~via_obstacle(map, segments, [new_row, new_col], [goal_y, goal_x]) ...
            && norm([new_row, new_col] - [goal_y, goal_x]) <= max_connect_length
        % connect to goal
        tree_connections = [tree_connections; goal_idx, new_idx];
        node_coords = [node_coords; goal_y, goal_x];
        map(goal_y, goal_x) = 2;
        line([new_col, goal_x], [new_row, goal_y], 'Color','m','LineWidth',1.5);
        goal_found = true;
        fprintf('Goal reached at iteration %d\n', iter);
    end

    % optional: progress print every few thousand iter
    if mod(iter,10000) == 0
        fprintf('Iter %d, nodes %d\n', iter, size(tree_connections,1));
    end
end

toc
fprintf('Iterations performed: %d. Goal found: %d\n', iter, goal_found);

%% Backtrack route if goal found
if goal_found
    route = construct_route(tree_connections, start_idx, goal_idx);
    % Plot final path
    for i = 1:(numel(route)-1)
        [r1,c1] = ind2sub(size(map), route(i));
        [r2,c2] = ind2sub(size(map), route(i+1));
        plot([c1,c2],[r1,r2],'g-','LineWidth',2);
    end
else
    warning('Goal not found within max iterations.');
end

%% --- Functions ---
function blocked = via_obstacle(map, segments, p1, p2)
    % p1 and p2 are [row, col] (y,x). Returns true if any sampled point is obstacle.
    blocked = false;
    xs = round(linspace(p1(2), p2(2), segments));
    ys = round(linspace(p1(1), p2(1), segments));
    xs = min(max(xs,1), size(map,2));
    ys = min(max(ys,1), size(map,1));
    for k = 1:numel(xs)
        if map(ys(k), xs(k)) == 1
            blocked = true;
            return;
        end
    end
end

function route = construct_route(tree_connections, start_idx, goal_idx)
    % tree_connections rows: [node_idx, parent_idx]
    route = goal_idx;
    idx = find(tree_connections(:,1) == route(1), 1);
    if isempty(idx), error('Goal node not found in tree connections'); end
    parent = tree_connections(idx,2);
    while parent ~= 0 && ~isempty(parent)
        route = [parent; route];
        idx = find(tree_connections(:,1) == parent, 1);
        if isempty(idx), break; end
        parent = tree_connections(idx,2);
    end
    if route(1) ~= start_idx
        warning('Backtracking did not reach start node!');
    end
end
