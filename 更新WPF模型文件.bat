@echo off
chcp 65001 >nul
echo ========================================
echo 更新 WPF 项目的模型文件和 DLL
echo ========================================
echo.

set WPF_DIR=WPF_Classifier_Demo\bin\x64\Debug\net6.0-windows

echo [1/2] 复制分类器 DLL 和模型文件...
copy /Y CPP\build\bin\Release\ClassifierDLL.dll %WPF_DIR%\
copy /Y CPP\build\bin\Release\lightgbm_model.onnx %WPF_DIR%\
copy /Y CPP\build\bin\Release\scaler_params.json %WPF_DIR%\
copy /Y CPP\build\bin\Release\label_mapping.json %WPF_DIR%\

echo.
echo [2/2] 复制数据转换 DLL...
copy /Y Data_Transform\matlab.opencv.2\build\bin\Release\DataTransformDLL.dll %WPF_DIR%\

echo.
echo ========================================
echo ✓ 更新完成！
echo ========================================
echo.
echo 现在可以运行 WPF 程序了：
echo   cd WPF_Classifier_Demo
echo   dotnet run
echo.
pause
