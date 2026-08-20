% STEP 1: Read the maze image
maze_img = imread('Screenshot 2025-09-08 182959.png');
% STEP 2: Convert to grayscale (if not already)
gray_maze = rgb2gray(maze_img);

% STEP 3: Convert to binary image (black/white)
bw_maze = imbinarize(gray_maze);

% STEP 4: Invert image so that:
% Walls = 0 (black), Path = 1 (white)
input_map = bw_maze;

% STEP 5: Resize (optional) to reduce resolution if needed% STEP 6: Display the binary maze map
figure;
imshow(input_map);
title('Binary Maze Map');
grid on

[nrow,ncols] =size(input_map);
map =zero(nrow,ncols);
dist_fron_start=0;
steps=0