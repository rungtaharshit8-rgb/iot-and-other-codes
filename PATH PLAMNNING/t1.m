pic = imread("/MATLAB Drive/PATH PLAMNNING/Screenshot 2025-09-08 182959.png");
grayPic = rgb2gray(pic);
imagemask = grayPic < 100;   % Original obstacle map
imageresize = imresize(imagemask, [520, 520]);

safeDist = 6;
se = strel('disk', safeDist);
inflatedMask = imdilate(imageresize, se); 

safeMap = inflatedMask;  

mymap = binaryOccupancyMap(5.2, 5.2, 100);
setOccupancy(mymap, safeMap);
show(mymap);


%%
prm =mobileRobotPRM;
%prm.NumNodes=50;
prm.ConnectionDistance=80;

prm.Map=mymap;
show(prm);


%%
disp('click for start point');
startlocal =ginput(1);
disp('click for end point')
endlocal =ginput(1);

path =findpath(prm,startlocal,endlocal);

%%

while isempty(path)
    prm.NumNodes=prm.NumNodes+40;
    update(prm);

    path =findpath(prm,startlocal,endlocal);
    show(prm);
    pause(1);
end