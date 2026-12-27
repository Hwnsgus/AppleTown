# 창업과 직원 계약

![영업 중인 빵집](Gallery/StartupOpen.png)

## 놀아 보기

- 광장의 마을 매니저 두리에게 **가게 창업하기**를 부탁한다. 카페, 빵집, 잡화점 가운데 하나를 고르고 [간판 이름을 직접 쓰면](Services.md) 점포에 계산대가 생긴다. 창업은 무료이고 마감 중에는 언제든 종류와 이름을 바꿀 수 있다. 계산대 자리에 있던 가구는 가방으로 돌아온다.
- **장사 시작**을 누르면 문이 열린다. 밖에 나와 있던 주민이 손님으로 온다. 왼쪽 주문을 누르면 포장해서 건넨다.
- **가게 관리**에서 메뉴를 넣고 빼고, 직원을 만나고, 오늘의 장부를 본다.
- **장사 마감**을 누르면 매출에서 재료값과 급료를 뺀 돈이 지갑에 들어온다. 지갑이 가득 차면 금고에 남고 나중에 받을 수 있다.
- 물건은 시간대마다 12개씩 준비된다. 기다리던 손님은 40초 뒤에 그냥 돌아간다. 벌점은 없다.
- 직원이 있으면 주인이 나가도 장사가 이어진다. 직원이 없을 때 나가면 자동으로 마감하고 정산한다.

![메뉴와 장부](Gallery/StartupShop.png)

## 직원 계약

직원은 두 명까지다. 친밀도 점수 150(단짝)을 100으로 놓고 0~100으로 보여 준다. 친밀도 80은 점수 120이다.

| 친밀도 | 계약 | 계약금 | 하루 급료 |
| --- | --- | ---: | ---: |
| 0 | 직원 계약 | 300 | 80 |
| 50 | 직원 계약 | 200 | 65 |
| 79 | 직원 계약 | 140 | 55 |
| 80 | 친구 계약, "친구 좋은 게 뭐냐, 내가 도와줄게!" | 없음 | 30 |
| 100 | 친구 계약 | 없음 | 20 |

- 일하는 주민과 더 친해지면 **다시 계약**으로 조건을 낮출 수 있다. 계약금은 다시 내지 않고 조건이 나빠지지도 않는다.
- 급료는 물건이 팔린 날에 한 번, 금고에 있는 돈에서만 나간다. 빚은 생기지 않는다.
- 직원은 성격의 일과표에서 깨어 있는 시간에만 나온다. 영업 중 주문이 오면 주인에게 4초를 주고 그다음 직원이 처리한다.
- 계약을 끝내려면 두 번 눌러야 한다. 끝낸 뒤 다시 계약하면 그때의 친밀도로 조건을 정한다.

![보통 계약](Gallery/StartupWage.png)
![친구 계약](Gallery/StartupFriend.png)

대사는 [Dialogue.csv](../Data/NPC/Dialogue.csv)의 `StaffTerms`(보통 조건), `StaffFriend`(친구 조건), `StaffYes`(계약), `StaffLater`(다음에), `StaffBye`(끝), `StaffWork`(근무 중), `ShopOrder`(손님 주문), `ShopServed`(받은 뒤)다. 성격마다 다르게 적혀 있고 [고치는 방법](Residents.md)은 다른 대사와 같다.

## 고치기

- 업종, 물건, 값, 이름 후보: `Business/Startup/TownTrades.cpp`. 표에 한 묶음을 추가하면 새 업종이 된다. 지금 화면은 업종 3개, 물건 6개, 추천 이름 4개에 맞춰져 있다. 재료값은 값의 40%다.
- 계약 조건과 친구 기준: `UTownHiringSubsystem::Terms`, `FriendFrom`.
- 손님 간격, 기다리는 시간: `TownBusinessSubsystem.cpp`의 `Look`, `Patience`.

## 코드 구성

| 책임 | 위치 |
| --- | --- |
| 업종과 물건 | `Business/Startup/TownTrades` |
| 가게의 종류, 이름, 메뉴 | `Business/Startup/TownBusinessComponent` |
| 장부와 금고 | `Business/Startup/TownLedgerComponent` |
| 준비한 물건 수 | `Business/Cafe/TownCafeStockComponent` (`Shelf`) |
| 포장하는 동작 | `Business/Startup/TownServeAbility` (`State.Work.Serving`), 주인과 직원이 함께 사용 |
| 창업, 손님, 근무, 정산 순서 | `Business/Startup/TownBusinessSubsystem` |
| 직원 계약 기록 | `Business/Employment/TownStaffComponent` |
| 계약 대화와 조건 | `Business/Employment/TownHiringSubsystem` |
| 열린 화면과 고른 것 | `Player/Owning/TownOwnerDesk` |
| 화면 그리기 | `Player/UI/TownBusinessHUD.cpp` |
| 계산대와 자리 | `Object/Building/TownCounter`, 가게에 들어갈 때 생성 |
| 주민을 가게 안팎으로 옮기기 | `TownRoutineSubsystem::StepIn`, `StepOut` |

저장 버전은 7이다. `SubProject.Startup`이 규칙과 전체 흐름을 검사한다. 개발용 실행에 `-TownNoSave -ExecCmds=Town.StartupGallery`를 붙이면 화면을 캡처한다. 계산대와 빵은 `Tools/Art/build_startup.py`로 만들고 `-ArtGroup=Startup`으로 임포트한다.

## 아직 없는 것

- "이런 건 어때?"에 적은 자유 아이디어를 AI가 제안서로 바꿔 주는 기능. 어떤 서비스를 쓸지, 비용과 키를 어디에 둘지 정해야 한다.
- 가게 이름 직접 입력. 저장 형식은 12자 이하의 아무 이름이나 받지만 화면은 후보 네 개만 보여 준다.
- 직원의 농땡이 같은 작은 사건.
