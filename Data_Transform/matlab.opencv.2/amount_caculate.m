%% 处理多个子文件夹的特征提取
clear; close all; fclose all;
clc

%% 初始化参数
PINV_M = single([1.06313710415800,0.172321720531012,-1.04169954034527,-0.00269925519155252;
    0.800983681993419,0.750845549814286,0.152517156467064,-0.140928983650618;
    0.687561481866898,-0.166478697159463,0.620191022086993,0.109991480276014;
    0.884953142578051,0.0863673297117593,-0.102836971456541,-0.848878547933411]); % 自定义变量
[fb, fa] = butter(5, 10/(300/2), 'low'); % 使用5阶巴特沃斯滤波器
NmedF = 5;

%% 获取母路径
disp('请输入母路径（包含所有Sun开头的文件夹）:');
mainFolder = input('> ', 's');
if ~exist(mainFolder, 'dir')
    error('指定的路径不存在: %s', mainFolder);
end
cd(mainFolder);

%% 查找所有Sun开头的子文件夹
subfolders = dir('Sun*');
subfolders = subfolders([subfolders.isdir]);

if isempty(subfolders)
    error('在母路径下未找到以Sun开头的子文件夹。');
end

num_folders = length(subfolders);
fprintf('找到 %d 个子文件夹\n', num_folders);

%% 处理所有子文件夹
all_ParInfo = [];

for folder_idx = 1:num_folders
    current_folder = subfolders(folder_idx).name;
    fprintf('处理文件夹: %s\n', current_folder);
    
    folder_path = fullfile(mainFolder, current_folder);
    
    try
        %% 读取二进制文件
        ch1_path = fullfile(folder_path, 'ch1.bin');
        D = dir(ch1_path);
        DataLen = D.bytes/2;
        
        fid = fopen(ch1_path, 'r');
        ch1 = uint16(fread(fid, [1, DataLen], 'uint16'));
        fclose(fid);
        
        fid = fopen(fullfile(folder_path, 'ch2.bin'), 'r');
        ch2 = uint16(fread(fid, [1, DataLen], 'uint16'));
        fclose(fid);
        
        fid = fopen(fullfile(folder_path, 'ch3.bin'), 'r');
        ch3 = uint16(fread(fid, [1, DataLen], 'uint16'));
        fclose(fid);
        
        fid = fopen(fullfile(folder_path, 'ch4.bin'), 'r');
        ch4 = uint16(fread(fid, [1, DataLen], 'uint16'));
        fclose(fid);
        
        fid = fopen(fullfile(folder_path, 'ch5.bin'), 'r');
        ch5 = uint16(fread(fid, [1, DataLen], 'uint16'));
        fclose(fid);
        
        %% 滤波处理
        ch1 = medfilt1(single(ch1), NmedF);
        ch2 = medfilt1(single(ch2), NmedF);
        ch3 = medfilt1(single(ch3), NmedF);
        ch4 = medfilt1(single(ch4), NmedF);
        ch5 = medfilt1(single(ch5), NmedF);
        
        %% 计算stokes
        stokes = PINV_M * [ch2; ch3; ch4; ch5];
        clear ch2 ch3 ch4 ch5
        
        %% 信号处理
        stokesI = stokes(1,:);
        stokes_fI = lowfilter(stokesI, fa, fb);
        EffSig_unprocessed = (stokes_fI > 1000);
        EffSig = fill_short_zeros(EffSig_unprocessed, 9);
        
        %% 画图验证（注释掉，但保留函数）
        plotColoredLine(stokes_fI, EffSig);
        
        %% 特征提取
        ParInfo = Single_Particle_Signal(EffSig, stokes_fI, DataLen, stokes, ch1);
        
        if ~isempty(ParInfo)
            all_ParInfo = [all_ParInfo; ParInfo];
        end
        
    catch ME
        warning('处理文件夹 %s 时出错: %s', current_folder, ME.message);
    end
end

%% 保存结果
if ~isempty(all_ParInfo)
    writematrix(all_ParInfo, 'data.csv');
    fprintf('\n处理完成，提取了 %d 个特征\n', size(all_ParInfo, 1));
    fprintf('结果已保存到: %s\n', fullfile(mainFolder, 'data.csv'));
else
    fprintf('未提取到任何特征。\n');
end

%% 辅助函数
function EffSignal = fill_short_zeros(EffSignal, minL)
diff_IDX = diff([1, EffSignal, 1]);
starts = find(diff_IDX == -1);
ends = find(diff_IDX == 1) - 1;
short_segments = (ends - starts + 1) < minL;
for n = find(short_segments)
    EffSignal(starts(n):ends(n)) = 1;
end
end

function ParInfo = Single_Particle_Signal(EffSig, stokes_I, DataLen, stokes, ch5)
[one_segments, len_one_segments] = find_one_segments(EffSig);
% 第1段
startn = one_segments(1,1);
endn = one_segments(2,1);
while startn ~= 1 && stokes_I(startn) > stokes_I(startn-1)
    EffSig(startn-1) = true;
    startn = startn-1;
end
while stokes_I(endn) > stokes_I(endn+1)
    EffSig(endn+1) = true;
    endn = endn+1;
end
% 最后1段
startn = one_segments(1,end);
endn = one_segments(2,end);
while stokes_I(startn) > stokes_I(startn-1)
    EffSig(startn-1) = true;
    startn = startn-1;
end
while endn ~= DataLen && stokes_I(endn) > stokes_I(endn+1)
    EffSig(endn+1) = true;
    endn = endn+1;
end
% 2至end-1段
for n1 = 2:len_one_segments-1
    startn = one_segments(1,n1);
    endn = one_segments(2,n1);
    while stokes_I(startn) > stokes_I(startn-1) && ~EffSig(startn-1) && ~EffSig(startn-2)
        EffSig(startn-1) = true;
        startn = startn-1;
    end
    while stokes_I(endn) > stokes_I(endn+1) && ~EffSig(endn+1) && ~EffSig(endn+2)
        EffSig(endn+1) = true;
        endn = endn+1;
    end
end
[one_segments, len_one_segments] = find_one_segments(EffSig);
% 20个特征
ParInfo = zeros(len_one_segments, 20);
for n = 1:len_one_segments
    idx = one_segments(1,n):one_segments(2,n);
    Tem = [stokes(:,idx); ch5(idx)];
    Tem(2:4,:) = Tem(2:4,:) ./ Tem(1,:);
    ParInfo(n,1:5) = mean(Tem, 2);
    ParInfo(n,6:10) = median(Tem, 2);
    ParInfo(n,11:15) = max(Tem, [], 2)';
    ParInfo(n,16:20) = std(Tem, 0, 2)';
end
end

function [one_segments, len_one_segments] = find_one_segments(Signal)
padded_IDX = [false, Signal, false];
diff_IDX = diff(padded_IDX);
one_starts = find(diff_IDX == 1);
one_ends = find(diff_IDX == -1) - 1;
one_segments = [one_starts; one_ends];
len_one_segments = length(one_starts);
end

function filtered_signal = lowfilter(original_signal, a, b)
filtered_signal = filtfilt(b, a, double(original_signal));
filtered_signal = single(filtered_signal);
end

%% 画图函数
function plotColoredLine(Signal, EffSig)
figure('Color','w')
x = 1:length(Signal);
plot(x, Signal, 'Color','k');hold on
[one_segments,len_one_segments] = find_one_segments(EffSig);
colorl = true;
for n = 1:len_one_segments
    idx = one_segments(1,n):one_segments(2,n);
    if colorl
        plot(x(idx), Signal(idx), 'Color','b');hold on
        colorl = false;
    else
        plot(x(idx), Signal(idx), 'Color','r');hold on
        colorl = true;
    end
end
end