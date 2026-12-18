Han Monitor | Windows x64

1. ZIP 전체를 원하는 폴더에 압축 해제합니다. HanWidget.exe와 HanWidget.runtime 폴더를 함께 둡니다.
2. HanWidget.exe를 실행하면 CPU 및 메모리 사용률이 표시됩니다.
3. CPU 온도까지 보려면 PawnIO 드라이버가 필요합니다. 설치되어 있지 않다면 공식 사이트 https://pawnio.eu/ 에서 설치합니다.
4. 위젯의 LINK를 클릭하고 HanSensors.exe의 관리자 권한 요청을 승인합니다.
   LHM이 표시되면 센서 보조 프로그램이 연결된 상태입니다. 별도의 Libre Hardware Monitor 앱은 필요 없습니다.

온도 읽기
CPU PACKAGE는 CPU 패키지 온도, CORE MAX는 현재 가장 뜨거운 코어의 온도입니다.
ACPI / TZ00은 펌웨어가 제공하는 온도 영역이며 CPU 온도와 다를 수 있습니다.
N/A 또는 -- 는 센서 값을 읽지 못했다는 뜻입니다. 지원 범위는 PC에 따라 달라집니다.

사용 방법
드래그로 위치를 바꾸고 PIN으로 항상 위 표시를 켜거나 끕니다.
닫기 버튼을 누르면 위젯이 종료되며 센서 보조 프로그램도 약 16초 후 종료됩니다.
매번 LINK를 누르지 않으려면 바로가기의 대상에서 실행 파일 경로 뒤에 공백과 --sensors 를 추가합니다.
관리자 권한 요청은 계속 표시됩니다.

센서 보조 프로그램은 Windows x64용 .NET Framework 4.8 환경을 권장합니다.
이 패키지는 코드 서명되지 않았습니다. 배포처와 ZIP 해시를 확인한 뒤 실행하세요.
PawnIO는 ZIP에 포함되지 않으며 위젯 폴더를 삭제해도 자동 제거되지 않습니다.
