' MelodyMind 无控制台启动器
' 用途: 双击启动应用，不显示黑色命令行窗口

Set WshShell = CreateObject("WScript.Shell")
Set FSO = CreateObject("Scripting.FileSystemObject")

' 配置路径
ProjectDir = FSO.GetParentFolderName(WScript.ScriptFullName)
ExePath = ProjectDir & "\release\MelodyMind.exe"
QtDir = "D:\QTfile\5.12.11\mingw73_64\bin"
MinGWDir = "D:\QTfile\Tools\mingw730_64\bin"

' 检查文件是否存在
If Not FSO.FileExists(ExePath) Then
    MsgBox "错误: 未找到 MelodyMind.exe" & vbCrLf & _
           "请先编译项目!" & vbCrLf & vbCrLf & _
           "提示: 运行 dev.bat 选择 [3] 重新编译", _
           vbCritical, "MelodyMind - 启动失败"
    WScript.Quit 1
End If

' 设置环境变量并启动
EnvPath = QtDir & ";" & MinGWDir & ";" & WshShell.ExpandEnvironmentStrings("%PATH%")

' 构建启动命令
Command = """ & ExePath & """

' 启动应用 (隐藏控制台窗口)
WshShell.Run Command, 1, False ' 1 = 正常窗口显示, False = 不等待
