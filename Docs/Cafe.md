# 카페 알바

![내 집 옆 몽글 카페](Gallery/Cafe.png)

## 놀아 보기

- 내 집 서쪽의 **몽글 카페** 앞에서 **F**로 안내판을 보고 **알바 시작**을 누르면 일을 시작한다. 밖에 있던 주민이 손님으로 온다. 자리는 세 개다.
- 왼쪽 주문표를 보고 잔, 음료, 더하기를 고른 뒤 **F**로 따른다. 초록 칸에서 다시 **F**를 누르면 딱 맞게 따른 것이고 15닢을 더 받는다. 넘쳐도 값은 그대로다.
- 다시 **F**를 누르면 건네고 돈을 받는다. 주문과 다른 음료도 건넬 수 있다. 값은 절반이고 주민의 반응이 달라진다.
- 재료는 아침, 오후, 저녁, 밤마다 12잔씩 채워진다. 따르다 그만두면 재료가 줄지 않는다.
- **Esc**로 언제든 그만둔다. 남은 주문은 사라질 뿐 벌점이 없다.
- 밖에 있는 주민이 없으면 손님도 없다. 밤에는 나리만 올 수 있다.
- 세 잔을 건넨 주민은 단골이 되어 평소 대화에서 카페 이야기를 꺼낸다. 음료를 건네면 친밀도도 대화한 만큼 오른다.

![알바 시작 안내판](Gallery/CafeNotice.png)
![주문표와 재료](Gallery/CafeOrder.png)
![따르기](Gallery/CafePour.png)
![다른 음료를 받은 주민](Gallery/CafeWrong.png)

## 메뉴

| 음료 | 잔 | 음료 | 더하기 | 값 |
| --- | --- | --- | --- | ---: |
| 마을 커피 | 머그잔 | 커피 | 그대로 | 50 |
| 몽글 라테 | 머그잔 | 커피 | 우유 거품 | 70 |
| 꿀 홍차 | 머그잔 | 홍차 | 꿀 | 70 |
| 꽃잎 냉차 | 유리잔 | 홍차 | 꽃잎 | 75 |
| 사과 에이드 | 유리잔 | 사과즙 | 꿀 | 80 |
| 꿀우유 | 머그잔 | 우유 | 꿀 | 65 |

`Business/Cafe/TownCafeMenu.cpp`에서 값과 조합을 고친다. 대사는 [Dialogue.csv](../Data/NPC/Dialogue.csv)의 `Cafe`, `CafeOrder`, `CafeServed`, `CafeWrong`, `Regular` 주제다. [고치는 방법](Residents.md)은 다른 대사와 같다.

## 코드 구성

| 책임 | 위치 |
| --- | --- |
| 음료와 값 | `Business/Cafe/TownCafeMenu` |
| 남은 재료 | `Business/Cafe/TownCafeStockComponent` |
| 따르는 동작의 시간과 취소 | `Business/Cafe/TownBrewAbility` (`State.Work.Brewing`) |
| 손님, 주문, 정산 순서 | `Business/Cafe/TownCafeSubsystem` |
| 누구에게 몇 잔을 건넸는지 | `Business/Employment/TownWorkRecordComponent` |
| 화면에서 고른 것 | `Player/Working/TownCafeShift` |
| 건물과 자리 | `Object/Building/TownCafe` |

돈이 가득 차 받지 못하면 주문이 남고 정산만 다시 한다. 한 주문은 한 번만 정산한다. 같은 따르기 능력을 주민도 쓸 수 있지만 지금은 주민이 스스로 일하지 않는다. 카페 기록은 저장 버전 6부터 있다. 카페 자리에 있던 가구는 가방으로 돌아온다.

`SubProject.Cafe`가 주문, 취소, 재료 부족, 중복 정산, 저장을 검사한다. 개발용 실행에 `-TownNoSave -ExecCmds=Town.CafeGallery`를 붙이면 화면을 캡처한다. 모델은 `Tools/Art/build_cafe.py`로 만들고 카페는 `Tools/Town/place_cafe.py`로 맵에 한 번만 추가한다.
