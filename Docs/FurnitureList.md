# 사과마을 가구 57종

게임 안에서 직접 발견하고 싶다면 [도감 사용법](FurnitureCatalog.md)부터 읽어 주세요. 아래 표는 개발용으로 모든 가구와 제작법을 공개합니다.

[통합 Blender 파일](../ArtSource/Library/OrchardFurniture.blend) · [신규 34종만 보기](Gallery/CatalogStudio.png) · [전체 가구표 원본 크기로 보기](Gallery/FurnitureIndex.png)

![여덟 분류와 가구 48종의 도감 번호, 크기, 가격](Gallery/FurnitureIndex.png)

## 표 읽기

- **번호**는 전체 도감의 자리입니다. 종류별로 보아도 같은 번호를 씁니다. **칸**은 회전하기 전 가로 × 세로입니다. 집과 섬에서 같은 가구를 씁니다.
- **선물**은 이사 선물로 한 번 받는 개수입니다. **닢**은 가구 한 개의 구매가와 재주문 가격입니다. 판매가는 절반입니다. 가판대는 울타리를 5개 단위로 팝니다.
- **작업대**는 위에서 아래로 세 줄입니다. `가` 나뭇가지, `판` 판자, `돌` 돌멩이, `꽃` 들꽃, `조` 조가비, `천` 포근한 천, `·` 빈칸을 뜻합니다. 좌우로 뒤집거나 빈칸 안에서 옮겨도 됩니다. 울타리는 4개씩, 나머지 가구는 1개씩 나옵니다. 나뭇가지 두 개를 가로로 붙이면 판자 3개가 됩니다.
- **저장 ID**는 가방·배치·가판대·제작·저장이 함께 쓰는 값입니다. 아이콘을 누르면 원본을 볼 수 있습니다. 예를 들어 `Furniture.Picket`에는 `SM_Picket`과 `T_Picket`이 연결됩니다.

[의자와 소파](#의자와-소파) · [침대와 탁자](#침대와-탁자) · [수납과 작업](#수납과-작업) · [조명과 장식](#조명과-장식) · [주방과 카페](#주방과-카페) · [욕실과 생활](#욕실과-생활) · [음악과 취미](#음악과-취미) · [정원과 마을](#정원과-마을)

## 의자와 소파

| 번호 | 아이콘 | 가구 | 칸 | 선물 | 닢 | 작업대 | 저장 ID |
| ---: | :---: | --- | :---: | ---: | ---: | :---: | --- |
| 02 | [<img src="../ArtSource/Icons/T_Chair.png" width="56" alt="꽃잎 의자">](../ArtSource/Icons/T_Chair.png) | 꽃잎 의자 | 1×1 | 6 | 240 | 판 꽃 ·<br>판 천 판<br>판 · 판 | `Furniture.Chair` |
| 04 | [<img src="../ArtSource/Icons/T_Bench.png" width="56" alt="공원 벤치">](../ArtSource/Icons/T_Bench.png) | 공원 벤치 | 2×1 | 4 | 180 | 판 판 판<br>판 판 판<br>돌 · 돌 | `Furniture.Bench` |
| 08 | [<img src="../ArtSource/Icons/T_Sofa.png" width="56" alt="살구 소파">](../ArtSource/Icons/T_Sofa.png) | 살구 소파 | 2×1 | 8 | 640 | 천 · 천<br>천 천 천<br>판 판 판 | `Furniture.Sofa` |
| 14 | [<img src="../ArtSource/Icons/T_Stool.png" width="56" alt="그루터기 의자">](../ArtSource/Icons/T_Stool.png) | 그루터기 의자 | 1×1 | – | 100 | 판 판 판<br>가 · 가<br>· · · | `Furniture.Stool` |
| 15 | [<img src="../ArtSource/Icons/T_Deckchair.png" width="56" alt="파도 긴의자">](../ArtSource/Icons/T_Deckchair.png) | 파도 긴의자 | 1×2 | – | 200 | 천 · ·<br>천 · 판<br>판 · 판 | `Furniture.Deckchair` |
| 16 | [<img src="../ArtSource/Icons/T_ShellSeat.png" width="56" alt="진주 조개 의자">](../ArtSource/Icons/T_ShellSeat.png) | 진주 조개 의자 | 1×1 | – | 320 | 조 조 조<br>조 천 조<br>판 조 판 | `Furniture.ShellSeat` |

## 침대와 탁자

| 번호 | 아이콘 | 가구 | 칸 | 선물 | 닢 | 작업대 | 저장 ID |
| ---: | :---: | --- | :---: | ---: | ---: | :---: | --- |
| 06 | [<img src="../ArtSource/Icons/T_Bed.png" width="56" alt="꽃이불 침대">](../ArtSource/Icons/T_Bed.png) | 꽃이불 침대 | 1×2 | 8 | 460 | 천 천 천<br>판 판 판<br>판 · 판 | `Furniture.Bed` |
| 07 | [<img src="../ArtSource/Icons/T_Desk.png" width="56" alt="편지 책상">](../ArtSource/Icons/T_Desk.png) | 편지 책상 | 2×1 | 8 | 160 | 판 판 판<br>판 · 판<br>판 · 판 | `Furniture.Desk` |
| 10 | [<img src="../ArtSource/Icons/T_Table.png" width="56" alt="찻잔 탁자">](../ArtSource/Icons/T_Table.png) | 찻잔 탁자 | 1×1 | – | 110 | 판 판 판<br>· 판 ·<br>· 판 · | `Furniture.Table` |
| 17 | [<img src="../ArtSource/Icons/T_MoonBed.png" width="56" alt="초승달 침대">](../ArtSource/Icons/T_MoonBed.png) | 초승달 침대 | 2×2 | – | 740 | 천 조 천<br>천 천 천<br>판 천 판 | `Furniture.MoonBed` |
| 18 | [<img src="../ArtSource/Icons/T_Picnic.png" width="56" alt="소풍 식탁">](../ArtSource/Icons/T_Picnic.png) | 소풍 식탁 | 2×1 | – | 280 | 천 천 판<br>판 판 판<br>판 · 판 | `Furniture.Picnic` |
| 19 | [<img src="../ArtSource/Icons/T_Nightstand.png" width="56" alt="잠자리 협탁">](../ArtSource/Icons/T_Nightstand.png) | 잠자리 협탁 | 1×1 | – | 120 | 판 판 판<br>· 조 ·<br>판 · 판 | `Furniture.Nightstand` |

## 수납과 작업

| 번호 | 아이콘 | 가구 | 칸 | 선물 | 닢 | 작업대 | 저장 ID |
| ---: | :---: | --- | :---: | ---: | ---: | :---: | --- |
| 09 | [<img src="../ArtSource/Icons/T_Workbench.png" width="56" alt="튼튼 작업대">](../ArtSource/Icons/T_Workbench.png) | 튼튼 작업대 | 2×1 | 1 | 90 | 판 판 ·<br>판 판 ·<br>· · · | `Furniture.Workbench` |
| 12 | [<img src="../ArtSource/Icons/T_Shelf.png" width="56" alt="이야기 책장">](../ArtSource/Icons/T_Shelf.png) | 이야기 책장 | 2×1 | – | 480 | 판 판 판<br>천 천 천<br>판 판 판 | `Furniture.Shelf` |
| 20 | [<img src="../ArtSource/Icons/T_Dresser.png" width="56" alt="무지개 서랍장">](../ArtSource/Icons/T_Dresser.png) | 무지개 서랍장 | 1×1 | – | 240 | 판 천 판<br>판 천 판<br>판 판 판 | `Furniture.Dresser` |
| 21 | [<img src="../ArtSource/Icons/T_Wardrobe.png" width="56" alt="도토리 옷장">](../ArtSource/Icons/T_Wardrobe.png) | 도토리 옷장 | 2×1 | – | 430 | 천 천 천<br>판 조 판<br>판 판 판 | `Furniture.Wardrobe` |
| 22 | [<img src="../ArtSource/Icons/T_Cubby.png" width="56" alt="우편 정리장">](../ArtSource/Icons/T_Cubby.png) | 우편 정리장 | 2×1 | – | 260 | 판 판 판<br>조 천 조<br>판 판 판 | `Furniture.Cubby` |
| 23 | [<img src="../ArtSource/Icons/T_Sewing.png" width="56" alt="재봉 작업대">](../ArtSource/Icons/T_Sewing.png) | 재봉 작업대 | 2×1 | – | 350 | 천 천 조<br>판 조 판<br>판 · 판 | `Furniture.Sewing` |

## 조명과 장식

| 번호 | 아이콘 | 가구 | 칸 | 선물 | 닢 | 작업대 | 저장 ID |
| ---: | :---: | --- | :---: | ---: | ---: | :---: | --- |
| 03 | [<img src="../ArtSource/Icons/T_Lamp.png" width="56" alt="마을 가로등">](../ArtSource/Icons/T_Lamp.png) | 마을 가로등 | 1×1 | 6 | 140 | 돌 조 돌<br>· 돌 ·<br>· 돌 · | `Furniture.Lamp` |
| 13 | [<img src="../ArtSource/Icons/T_Campfire.png" width="56" alt="모닥불">](../ArtSource/Icons/T_Campfire.png) | 모닥불 | 1×1 | – | 150 | · 가 ·<br>가 가 가<br>돌 돌 돌 | `Furniture.Campfire` |
| 24 | [<img src="../ArtSource/Icons/T_TulipLight.png" width="56" alt="튤립 스탠드">](../ArtSource/Icons/T_TulipLight.png) | 튤립 스탠드 | 1×1 | – | 180 | 꽃 꽃 꽃<br>· 조 ·<br>돌 돌 돌 | `Furniture.TulipLight` |
| 25 | [<img src="../ArtSource/Icons/T_FloorLight.png" width="56" alt="반딧불 바닥등">](../ArtSource/Icons/T_FloorLight.png) | 반딧불 바닥등 | 1×1 | – | 90 | 조 조 ·<br>돌 돌 ·<br>· · · | `Furniture.FloorLight` |
| 26 | [<img src="../ArtSource/Icons/T_StarLantern.png" width="56" alt="별빛 랜턴">](../ArtSource/Icons/T_StarLantern.png) | 별빛 랜턴 | 1×1 | – | 210 | 조 조 조<br>조 · 조<br>돌 돌 돌 | `Furniture.StarLantern` |
| 27 | [<img src="../ArtSource/Icons/T_Rocket.png" width="56" alt="혜성 모형 로켓">](../ArtSource/Icons/T_Rocket.png) | 혜성 모형 로켓 | 1×1 | – | 330 | · 조 ·<br>조 천 조<br>천 판 천 | `Furniture.Rocket` |

## 주방과 카페

| 번호 | 아이콘 | 가구 | 칸 | 선물 | 닢 | 작업대 | 저장 ID |
| ---: | :---: | --- | :---: | ---: | ---: | :---: | --- |
| 28 | [<img src="../ArtSource/Icons/T_Oven.png" width="56" alt="체리 오븐">](../ArtSource/Icons/T_Oven.png) | 체리 오븐 | 1×1 | – | 310 | 돌 천 돌<br>조 조 조<br>천 돌 천 | `Furniture.Oven` |
| 29 | [<img src="../ArtSource/Icons/T_Fridge.png" width="56" alt="민트 냉장고">](../ArtSource/Icons/T_Fridge.png) | 민트 냉장고 | 1×1 | – | 380 | 천 천 조<br>돌 조 돌<br>천 돌 천 | `Furniture.Fridge` |
| 30 | [<img src="../ArtSource/Icons/T_CoffeeCart.png" width="56" alt="모닝 커피차">](../ArtSource/Icons/T_CoffeeCart.png) | 모닝 커피차 | 2×1 | – | 400 | 천 조 천<br>천 돌 천<br>판 판 판 | `Furniture.CoffeeCart` |
| 31 | [<img src="../ArtSource/Icons/T_BakeryCase.png" width="56" alt="빵집 진열대">](../ArtSource/Icons/T_BakeryCase.png) | 빵집 진열대 | 2×1 | – | 420 | 판 판 판<br>천 천 천<br>조 천 조 | `Furniture.BakeryCase` |
| 32 | [<img src="../ArtSource/Icons/T_TeaShelf.png" width="56" alt="꽃차 찻장">](../ArtSource/Icons/T_TeaShelf.png) | 꽃차 찻장 | 1×1 | – | 200 | 판 조 판<br>조 꽃 조<br>판 판 판 | `Furniture.TeaShelf` |
| 33 | [<img src="../ArtSource/Icons/T_Gelato.png" width="56" alt="젤라토 수레">](../ArtSource/Icons/T_Gelato.png) | 젤라토 수레 | 2×1 | – | 360 | 천 꽃 천<br>천 꽃 천<br>판 조 판 | `Furniture.Gelato` |

## 욕실과 생활

| 번호 | 아이콘 | 가구 | 칸 | 선물 | 닢 | 작업대 | 저장 ID |
| ---: | :---: | --- | :---: | ---: | ---: | :---: | --- |
| 34 | [<img src="../ArtSource/Icons/T_Washstand.png" width="56" alt="물방울 세면대">](../ArtSource/Icons/T_Washstand.png) | 물방울 세면대 | 1×1 | – | 190 | 조 조 조<br>돌 조 돌<br>판 · 판 | `Furniture.Washstand` |
| 35 | [<img src="../ArtSource/Icons/T_Bathtub.png" width="56" alt="구름 거품 욕조">](../ArtSource/Icons/T_Bathtub.png) | 구름 거품 욕조 | 2×1 | – | 370 | 천 조 천<br>조 조 조<br>돌 돌 돌 | `Furniture.Bathtub` |
| 36 | [<img src="../ArtSource/Icons/T_Washer.png" width="56" alt="소다 세탁기">](../ArtSource/Icons/T_Washer.png) | 소다 세탁기 | 1×1 | – | 320 | 천 돌 천<br>조 조 조<br>돌 천 돌 | `Furniture.Washer` |
| 37 | [<img src="../ArtSource/Icons/T_Laundry.png" width="56" alt="산들 빨랫대">](../ArtSource/Icons/T_Laundry.png) | 산들 빨랫대 | 2×1 | – | 150 | 가 가 가<br>천 가 천<br>가 · 가 | `Furniture.Laundry` |
| 38 | [<img src="../ArtSource/Icons/T_Mirror.png" width="56" alt="호수 전신거울">](../ArtSource/Icons/T_Mirror.png) | 호수 전신거울 | 1×1 | – | 210 | 조 조 조<br>· 조 ·<br>판 · 판 | `Furniture.Mirror` |
| 39 | [<img src="../ArtSource/Icons/T_Hamper.png" width="56" alt="버들 빨래통">](../ArtSource/Icons/T_Hamper.png) | 버들 빨래통 | 1×1 | – | 100 | 가 · 가<br>가 천 가<br>판 판 판 | `Furniture.Hamper` |

## 음악과 취미

| 번호 | 아이콘 | 가구 | 칸 | 선물 | 닢 | 작업대 | 저장 ID |
| ---: | :---: | --- | :---: | ---: | ---: | :---: | --- |
| 40 | [<img src="../ArtSource/Icons/T_Keyboard.png" width="56" alt="노을 전자건반">](../ArtSource/Icons/T_Keyboard.png) | 노을 전자건반 | 2×1 | – | 390 | 천 조 천<br>판 천 판<br>판 · 판 | `Furniture.Keyboard` |
| 41 | [<img src="../ArtSource/Icons/T_Gramophone.png" width="56" alt="나팔꽃 축음기">](../ArtSource/Icons/T_Gramophone.png) | 나팔꽃 축음기 | 1×1 | – | 290 | 조 조 조<br>· 조 천<br>판 천 판 | `Furniture.Gramophone` |
| 42 | [<img src="../ArtSource/Icons/T_Telescope.png" width="56" alt="별자리 망원경">](../ArtSource/Icons/T_Telescope.png) | 별자리 망원경 | 1×1 | – | 280 | 천 조 조<br>· 조 ·<br>판 · 판 | `Furniture.Telescope` |
| 43 | [<img src="../ArtSource/Icons/T_Easel.png" width="56" alt="들녘 이젤">](../ArtSource/Icons/T_Easel.png) | 들녘 이젤 | 1×1 | – | 160 | 꽃 꽃 꽃<br>판 천 조<br>판 · 판 | `Furniture.Easel` |
| 44 | [<img src="../ArtSource/Icons/T_Surfboard.png" width="56" alt="물결 서핑보드">](../ArtSource/Icons/T_Surfboard.png) | 물결 서핑보드 | 1×1 | – | 220 | 천 꽃 천<br>조 꽃 조<br>· 판 · | `Furniture.Surfboard` |
| 45 | [<img src="../ArtSource/Icons/T_Barbell.png" width="56" alt="새벽 운동대">](../ArtSource/Icons/T_Barbell.png) | 새벽 운동대 | 2×1 | – | 300 | 돌 천 돌<br>판 돌 판<br>돌 천 돌 | `Furniture.Barbell` |

## 정원과 마을

| 번호 | 아이콘 | 가구 | 칸 | 선물 | 닢 | 작업대 | 저장 ID |
| ---: | :---: | --- | :---: | ---: | ---: | :---: | --- |
| 01 | [<img src="../ArtSource/Icons/T_Picket.png" width="56" alt="나무 울타리">](../ArtSource/Icons/T_Picket.png) | 나무 울타리 | 1×1 | 30 | 30 | 판 가 판<br>판 가 판<br>· · · | `Furniture.Picket` |
| 05 | [<img src="../ArtSource/Icons/T_Sign.png" width="56" alt="새싹 이정표">](../ArtSource/Icons/T_Sign.png) | 새싹 이정표 | 1×1 | 4 | 100 | 판 판 판<br>· 가 ·<br>· 가 · | `Furniture.Sign` |
| 11 | [<img src="../ArtSource/Icons/T_Planter.png" width="56" alt="들꽃 화단">](../ArtSource/Icons/T_Planter.png) | 들꽃 화단 | 1×1 | – | 200 | 꽃 꽃 꽃<br>돌 · 돌<br>돌 돌 돌 | `Furniture.Planter` |
| 46 | [<img src="../ArtSource/Icons/T_Fountain.png" width="56" alt="연꽃 분수">](../ArtSource/Icons/T_Fountain.png) | 연꽃 분수 | 2×2 | – | 500 | 꽃 조 꽃<br>조 천 조<br>천 돌 천 | `Furniture.Fountain` |
| 47 | [<img src="../ArtSource/Icons/T_Birdhouse.png" width="56" alt="지붕 새집">](../ArtSource/Icons/T_Birdhouse.png) | 지붕 새집 | 1×1 | – | 140 | 판 조 판<br>가 판 가<br>· 가 · | `Furniture.Birdhouse` |
| 48 | [<img src="../ArtSource/Icons/T_Citrus.png" width="56" alt="금귤 화분">](../ArtSource/Icons/T_Citrus.png) | 금귤 화분 | 1×1 | – | 170 | 꽃 꽃 꽃<br>가 가 가<br>돌 돌 돌 | `Furniture.Citrus` |

## 인형과 전시

박물관 전시방에 어울리는 9종이다. 다른 가구처럼 집과 섬에도 놓을 수 있다. 위의 가구표 그림에는 아직 들어 있지 않다. 이름과 가격은 임시값이다.

| 번호 | 아이콘 | 가구 | 칸 | 선물 | 닢 | 작업대 | 저장 ID |
| ---: | :---: | --- | :---: | ---: | ---: | :---: | --- |
| 49 | [<img src="../ArtSource/Icons/T_PlushApple.png" width="56" alt="사과 인형">](../ArtSource/Icons/T_PlushApple.png) | 사과 인형 | 1×1 | – | 260 | 꽃 · ·<br>천 천 ·<br>천 천 · | `Furniture.PlushApple` |
| 50 | [<img src="../ArtSource/Icons/T_AppleBasket.png" width="56" alt="사과 바구니">](../ArtSource/Icons/T_AppleBasket.png) | 사과 바구니 | 1×1 | – | 180 | 가 · 가<br>가 꽃 가<br>판 판 판 | `Furniture.AppleBasket` |
| 51 | [<img src="../ArtSource/Icons/T_AppleCart.png" width="56" alt="사과 수레">](../ArtSource/Icons/T_AppleCart.png) | 사과 수레 | 2×1 | – | 210 | 판 판 판<br>꽃 꽃 꽃<br>돌 · 돌 | `Furniture.AppleCart` |
| 52 | [<img src="../ArtSource/Icons/T_PlushKoi.png" width="56" alt="비단잉어 인형">](../ArtSource/Icons/T_PlushKoi.png) | 비단잉어 인형 | 1×1 | – | 320 | · 천 ·<br>천 조 천<br>· 꽃 · | `Furniture.PlushKoi` |
| 53 | [<img src="../ArtSource/Icons/T_PlushWhale.png" width="56" alt="고래 인형">](../ArtSource/Icons/T_PlushWhale.png) | 고래 인형 | 2×1 | – | 480 | 천 천 천<br>천 천 천<br>· 조 · | `Furniture.PlushWhale` |
| 54 | [<img src="../ArtSource/Icons/T_FishBowl.png" width="56" alt="동그란 어항">](../ArtSource/Icons/T_FishBowl.png) | 동그란 어항 | 1×1 | – | 260 | 조 · 조<br>조 꽃 조<br>조 조 조 | `Furniture.FishBowl` |
| 55 | [<img src="../ArtSource/Icons/T_PlushRex.png" width="56" alt="아기 공룡 인형">](../ArtSource/Icons/T_PlushRex.png) | 아기 공룡 인형 | 1×1 | – | 340 | 천 천 ·<br>천 천 ·<br>천 돌 · | `Furniture.PlushRex` |
| 56 | [<img src="../ArtSource/Icons/T_PlushLongneck.png" width="56" alt="긴목공룡 인형">](../ArtSource/Icons/T_PlushLongneck.png) | 긴목공룡 인형 | 2×1 | – | 520 | 천 · ·<br>천 · ·<br>천 천 천 | `Furniture.PlushLongneck` |
| 57 | [<img src="../ArtSource/Icons/T_HornSkull.png" width="56" alt="세뿔공룡 머리뼈">](../ArtSource/Icons/T_HornSkull.png) | 세뿔공룡 머리뼈 | 2×2 | – | 460 | 돌 조 돌<br>돌 천 돌<br>조 천 조 | `Furniture.HornSkull` |

## 개발 자료

2026-12-28 기준으로 [가구 데이터](../Source/SubProject/Private/Core/Inventory/TownItems.cpp), [저장 ID](../Source/SubProject/Public/Core/Inventory/TownItems.h), [제작법](../Source/SubProject/Private/Core/Crafting/TownRecipes.cpp), [이사 선물](../Source/SubProject/Private/Town/Save/TownOrchardSave.cpp)에서 추출했습니다. 가구 추가 방법과 검증 기록은 [가구 도감 인수인계](FurnitureCatalog.md)에 있습니다.
