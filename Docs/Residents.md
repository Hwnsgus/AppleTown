# 주민의 하루

![가로등이 켜진 밤](Gallery/DayNight.png)

## 놀아 보기

- 화면 오른쪽 위에 날짜와 시간이 나온다. 아침 06시, 오후 12시, 저녁 18시, 밤 0시에 시작하고 각각 실제 1시간이다. 게임을 끄면 시간도 멈춘다.
- **침대** 앞에서 **F**를 누르고 일어날 시간을 고른다. 야외나 주민 집에 놓은 침대도 된다. 건너뛴 시간만큼 사과가 자란다.
- 주민은 성격과 시간대에 맞춰 산책하고, 수다를 떨고, 집에 돌아간다. 놓아 둔 벤치, 의자, 소파에 앉고 침대에서 낮잠을 잔다. 가끔 [가판대](Market.md)를 구경하고 [카페](Cafe.md)에 들른다. 새 가구를 놓으면 가까운 주민이 보러 온다. 쓰는 중에 회수하면 놀라서 일어난다.
- 대화할수록 이웃, 아는 사이(20), 친구(60), 단짝(150)으로 가까워진다. 시간대마다 첫 대화 10점, 다음 두 번은 1점씩이다. 주민이 꾸민 것을 쓰고 있을 때 말을 걸면 시간대마다 한 번 3점을 더 준다. 점수는 줄지 않는다.
- 친구가 된 주민에게 말을 걸면 집에 초대한다. 그전에는 문이 잠겨 있다. 이 기능이 생기기 전에 가구를 놓아 둔 집은 계속 열려 있다.

![벤치에 앉은 주민과 대화](Gallery/DayTalk.png)
![일어날 시간 고르기](Gallery/DaySleep.png)

## 대사 고치기

[Dialogue.csv](../Data/NPC/Dialogue.csv)를 엑셀에서 열어 고치고 **CSV UTF-8** 형식으로 저장한다.

| 열 | 내용 |
| --- | --- |
| 첫 열 | 겹치지 않는 이름 |
| Personality | Lazy 게으름, Diligent 성실, Chatty 수다, Grumpy 까칠, Shy 소심, Any 모두 |
| Resident | 한 주민만 쓰는 대사일 때 ID. 보통 비워 둔다. |
| Topic | Daily 평소, Asleep 잠꼬대, AtHome 집, Invite 초대, New 새 가구, Path 길 위, Market 가판대, Cafe 카페 앞, CafeOrder 주문, CafeServed 맞는 음료, CafeWrong 다른 음료, Regular 단골, Staff… 와 Shop… [계약과 가게](Startup.md), Furniture 모든 가구, Furniture.Bench 같은 가구 ID |
| Phase | Morning, Afternoon, Evening, Night, Any |
| MinTier | 0 이웃, 1 아는 사이, 2 친구, 3 단짝부터 |
| Text | 48자 이하 |

에디터를 닫고 아래를 실행하면 게임에 반영된다. 주민 모델과 외형 에셋은 건드리지 않는다.

```powershell
& 'D:\EpicGames\UE_5.7\Engine\Binaries\Win64\UnrealEditor-Cmd.exe' "$PWD\SubProject.uproject" -unattended -nullrhi -run=pythonscript "-script=$PWD\Tools\NPC\setup_residents.py"
```

## 새 주민 추가

1. 맵에 `ATownNPCCharacter`와 `ATownDoor` 집을 놓는다. 액터 이름표, 주민 ID, 현관의 `Address`를 같게 한다.
2. [setup_residents.py](../Tools/NPC/setup_residents.py)의 `RESIDENTS`에 ID, 이름, 성격을 한 줄 추가하고 위 명령을 실행한다. 일과, 걷는 속도, 말투는 성격을 따라간다.
3. 디자인만 바꿀 때는 주민의 `Look`만 교체한다. ID는 저장 파일에 남으므로 출시 후에는 바꾸지 않는다.

## 코드 구성

| 책임 | 위치 |
| --- | --- |
| 시간의 유일한 소유자 | `Core/Time/TownClockSubsystem` |
| 일과표, 이동 순서, 가구 사용 조율 | `NPC/Schedule/TownRoutineSubsystem` |
| 주민 한 명의 현재 행동 | `NPC/Schedule/TownRoutineComponent` |
| 대사 선택과 초대, 문 잠금 | `NPC/TownNeighborSubsystem` |
| 플레이어별 친밀도 | `Player/Friendship/TownFriendshipComponent` |
| 플레이어 잠자기 | `Town/Rest/TownRestSubsystem` |
| 해와 하늘, 가로등 | `Town/Environment/TownDaylightSubsystem` |
| 앉기와 눕기 능력 | `Core/GAS/TownRestAbility` |

시간과 친밀도는 저장 버전 4부터 기록한다. `SubProject.Residents`가 대사표와 하루 흐름을 검사한다. 개발용 실행에 `-TownNoSave -ExecCmds=Town.DayGallery`를 붙이면 하루를 캡처한다.
