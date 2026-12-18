<img src="assets/conitor.svg" width="92" alt="Conitor">

# Conitor

Windows x64 바탕화면에서 CPU 온도와 사용률, 메모리 사용률을 확인하는 위젯입니다.

## 실행

[최신 릴리스](https://github.com/serve1103/conitor/releases/latest)에서 **Conitor-Windows-x64.zip**을 받아 전체 압축을 풀고 Conitor.exe를 실행하세요.
CPU 온도를 보려면 [PawnIO](https://pawnio.eu/)를 설치한 뒤 위젯의 LINK를 누르고 ConitorSensors.exe 실행을 승인하세요.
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

- Conitor.cpp는 Win32와 GDI+를 사용해 화면을 그립니다.
- ConitorSensors.cs는 LibreHardwareMonitorLib에서 센서를 읽고 로컬 공유 메모리로 값을 보냅니다.
- 별도 네트워크 서버를 열지 않습니다. [외부 라이브러리](licenses/NOTICE.txt)의 라이선스는 licenses 폴더에 있습니다.

## 나만의 아이콘 만들기

[SVG 원본](assets/conitor.svg)의 색이나 표정을 바꾼 후 Node.js 환경에서 아래 명령을 실행하세요.
이미 만든 ICO 파일이 있다면 assets/conitor.ico를 교체하고 빌드하면 됩니다.

~~~powershell
npm install --no-save --no-package-lock @resvg/resvg-js@2.6.2
node assets/icon.cjs
.\build.ps1
~~~

창 이름과 헤더는 Conitor.cpp의 문자열로, 파일 속성은 Conitor.rc로 편집합니다.
기존 버전과 센서를 공유하기 위해 내부 창 클래스와 공유 메모리 이름은 유지합니다.

## 라이선스

Conitor의 자체 코드와 아이콘은 [MIT 라이선스](LICENSE)로 배포합니다.
저작권 및 허가 고지를 유지하면 수정과 재배포, 상업적 이용이 가능합니다.
동봉한 외부 DLL은 [각 라이선스](licenses/NOTICE.txt)를 따릅니다.
