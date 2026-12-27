# 박물관 전시 가구

![전시 가구 28종](Gallery/Exhibits.png)

상점의 일일 가구 목록 또는 작업대 제작을 통해 얻는다. 전시실에서 꾸미기 모드로 위치와 방향을 정한다. 기존 화석·물고기 기증 기록과 별개로 방의 가구 배치에 저장된다.

| 분류 | 크기 | 종류 |
| --- | --- | --- |
| 골격 모형 | 2×1 | 브라키오사우루스, 티라노사우루스, 매머드, 트리케라톱스, 스테고사우루스, 벨로키랍토르 |
| 민물고기 모형 | 1×1 | 무지개송어, 메기, 퍼치, 강꼬치고기, 금붕어, 구피, 블루길, 미꾸라지 |
| 인형 | 1×1 | 리본 토끼, 미소, 나리, 토토, 보미, 루미, 두리, 버들, 보글, 샤미 |
| 전시실 가구 | 2×1 | 학예사의 책상, 광물 진열장, 관람용 벤치, 표본 책장 |

## 다시 만들기

프로젝트 루트에서 아래 명령을 실행하면 블렌더 원본과 아이콘을 다시 만들고 UE 에셋을 갱신한다. 원본을 직접 수정했다면 재생성 전에 별도로 보관한다.

~~~powershell
blender -b --factory-startup --python-exit-code 1 -P Tools/Art/build_exhibits.py
& 'D:/EpicGames/UE_5.7/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' "$pwd/SubProject.uproject" "-ExecutePythonScript=$pwd/Tools/Art/import_orchard.py" -ArtGroup=Exhibits -nullrhi -unattended -nop4
~~~
