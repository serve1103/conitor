# Han Monitor

Windows x64 바탕화면에서 CPU 온도와 사용률, 메모리 사용률을 확인하는 위젯입니다.

## 실행

[최신 릴리스](https://github.com/serve1103/han-monitor/releases/latest)에서 **HanMonitor-Windows-x64.zip**을 받아 전체 압축을 풀고 HanWidget.exe를 실행하세요.
CPU 온도를 보려면 [PawnIO](https://pawnio.eu/)를 설치한 뒤 위젯의 LINK를 누르고 HanSensors.exe 실행을 승인하세요.
팬 RPM과 온도는 기기별로 지원 범위가 다릅니다. [사용 안내](README-ko.txt)를 참고하세요.

## 빌드

Windows x64, Windows PowerShell 5.1, .NET Framework 4.8 및 LLVM-MinGW x64가 필요합니다.
LLVM-MinGW의 bin 디렉터리를 PATH에 추가하고 저장소 루트에서 다음 명령을 실행하세요.

~~~powershell
.\build.ps1
~~~

빌드 스크립트는 공식 LibreHardwareMonitor 배포본의 SHA-256을 확인하고 지정된 DLL만 복사합니다.
결과물은 해당 실행에서 만든 임시 빌드 폴더에 저장되며 ZIP 경로와 해시가 출력됩니다.

## 구성

- HanWidget.cpp는 Win32와 GDI+를 사용해 화면을 그립니다.
- HanSensors.cs는 LibreHardwareMonitorLib에서 센서를 읽고 로컬 공유 메모리로 값을 보냅니다.
- 별도 네트워크 서버를 열지 않습니다. [외부 라이브러리](licenses/NOTICE.txt)의 라이선스는 licenses 폴더에 있습니다.
