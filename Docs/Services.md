# 마을 매니저와 시설

![마을 매니저 두리](Gallery/ServiceMenu.png)

## 놀아 보기

- 내 집과 카페 앞 잔디밭에 있는 **두리**(미어캣)에게 F로 말을 걸면 창업, 마을 꾸미기, 집 대출금 갚기를 고를 수 있다.
- **가게 창업하기**: 종류를 고르고 간판 이름을 직접 쓴다. 이름은 12자까지다. 추천 이름을 눌러 채운 다음 고쳐도 된다. 간판을 보고 확정하면 광장 오른쪽 점포가 내 가게가 된다. 창업한 다음에는 **가게 새단장**으로 종류와 이름을 바꾼다. 영업 중에는 바꿀 수 없다.
- **마을 꾸미기**: 대화를 마치고 바로 꾸미기 화면을 연다. B 키로 여는 방법도 그대로다.
- **집 대출금 갚기**: 원하는 때에 원하는 만큼만 갚는다. 이자, 기한, 벌점, 강제 상환이 없다. 처음 금액 10,000닢은 **임시값**이다.
- **박물관**(버들, 비버): 과일 6종(사과, 배, 복숭아, 오렌지, 체리, 감), 물고기 20종, 화석 16종, 나뭇가지, 돌멩이, 들꽃, 조가비를 하나씩 기증한다. 기증하면 전시대에 놓이고 가까이서 F로 설명을 본다.
  - 중앙 방의 왼쪽은 **과일관**, 오른쪽은 **물고기관**, 뒤쪽은 **화석관**이다. 통로에서 F를 누르면 옮겨 간다. 방마다 24×24칸이고 화면이 플레이어를 따라간다. B로 인형 같은 가구를 놓을 수 있다.
  - 화석은 시간대가 바뀔 때 섬 잔디에 최대 두 개 나온다. 기증하지 않은 종류가 먼저 나온다. 땅과 가방, 가게, 창고에서는 모두 같은 화석 모양이고 도감과 박물관에서만 종류별 그림이 나온다. 16종을 모두 기증하면 화석관 가운데에 긴목공룡의 뼈가 선다.
- **옷가게**(보글, 스탠다드 푸들)와 **동사무소**(샤미, 샴고양이): 안에 들어가 대화할 수 있다. 하는 일은 아직 정하지 않았다.

![이름 쓰기](Gallery/ServiceName.png)
![박물관과 전시방](Gallery/MuseumPlay.png)

## 고치기

- 대사: [Dialogue.csv](../Data/NPC/Dialogue.csv)의 Resident가 `Duri`, `Beodeul`, `Bogeul`, `Syami`인 줄. 반영은 [Residents](Residents.md)의 명령과 같다. `{0}`은 가게 이름이다.
- 맡은 일: `Content/SubProject/NPC/Service/BP_Duri` 같은 블루프린트의 `Services` 목록. 이름과 외형은 `DA_Profile_*`이다.
- 대출금: `UTownLoanComponent::Principal`. 갚기 버튼의 금액은 `UTownServiceVisit::Sums`.
- 전시품: `TownItems.cpp`에서 `bCollectible`을 켠다. `L_Museum`에 `ATownExhibit`을 놓고 `Item`을 적으면 전시대가 된다. 전시대가 없어도 기증은 된다. 구역은 `UTownMuseumSubsystem::SectionOf`가 ID 앞부분으로 나눈다.
- 전시방: 배치는 [MuseumHalls.json](../ArtSource/Layout/MuseumHalls.json), 맵은 `L_MuseumFruit`, `L_MuseumFish`, `L_MuseumFossil`. [place_museum.py](../Tools/Town/place_museum.py)는 이미 있는 것을 건드리지 않는다. `-RefreshMuseum`은 `MuseumWing` 태그가 붙은 통로, 전시대, 충돌만 JSON 위치로 되돌린다. 모델 설명은 [MuseumModels](MuseumModels.md)에 있다. 새 물고기나 화석을 전시할 때는 `museum_halls.py`의 `ITEMS`와 JSON을 고치고 [place_finds.py](../Tools/Town/place_finds.py)를 돌린다. 빈 전시대만 채우고 없는 전시대만 더한다.
- 이미 꾸민 방에 고정물이 늘면, 들어갈 때 겹치는 가구만 가까운 빈칸으로 옮긴다(`UTownDecorationSubsystem::Settle`).
- 통로: `ATownDoor`의 `bPassage`와 바깥문의 `Wings`. 다음 방이 열린 뒤 이전 방을 닫고, 열지 못하면 있던 방에 남는다.
- 건물 위치: [Facilities.json](../ArtSource/Layout/Facilities.json). 실내 집기와 NPC 자리는 [Civic.json](../ArtSource/Layout/Civic.json).

## 코드 구성

| 책임 | 위치 |
| --- | --- |
| 일을 맡은 NPC 액터 | `NPC/Service/TownServiceNPC` (주민 명단과 일과에는 들어가지 않는다) |
| 부탁을 받아 해당 서브시스템에 맡기는 매니저 | `NPC/Service/TownServiceManager` |
| 남은 대출금 | `Town/Housing/TownLoanComponent` (플레이어마다) |
| 상환 | `Town/Housing/TownLoanSubsystem` |
| 기증 목록과 규칙 | `Town/Museum/TownMuseumSubsystem` (마을에 하나) |
| 전시대 | `Town/Museum/TownExhibit` |
| 대화가 어디까지 왔는지 | `Player/Visiting/TownServiceVisit` |
| 한글 입력 칸 | `Player/UI/TownNameField` (Slate 입력 칸을 HUD 위에 얹는다) |
| 화면 | `Player/UI/TownServiceHUD.cpp`, 버튼 앞 글자는 `Svc` |

매니저는 지금 그 NPC와 대화 중인 플레이어의 부탁만 듣는다. 새 역할은 `ETownService`에 값을 더하고 매니저에서 담당 서브시스템으로 넘긴다. `UTownBusinessSubsystem`에는 더하지 않는다.

## 에셋을 다시 넣을 때

캐릭터 원본은 `ArtSource/Keepers.blend`, 건물 원본은 `ArtSource/Civic.blend`다. 아래 스크립트를 `UnrealEditor-Cmd.exe SubProject.uproject -run=pythonscript -script=<파일>`로 순서대로 실행한다.

1. `Tools/Art/import_orchard.py`에 `-ArtGroup=Keepers -MeshesOnly`, 다음에 `-ArtGroup=Civic -MeshesOnly`
2. `Tools/Art/make_looks.py`에 `-LookGroup=Keepers`
3. `Tools/Town/place_services.py`. 이미 놓인 것은 건드리지 않는다. `-RefreshServices`를 주면 `TownService` 태그가 붙은 액터만 JSON의 위치로 다시 만든다.

## 저장

버전 8에서 `Loan`과 `Museum`이 생겼다. 이전 저장은 대출금 전액과 빈 박물관으로 시작한다. 새 건물 자리에 있던 가구는 가방으로, 가방이 가득하면 값만큼 닢으로 돌아온다. 떨어진 물건은 가까운 빈칸으로 옮긴다.
