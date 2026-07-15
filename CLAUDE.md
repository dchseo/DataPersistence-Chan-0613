# DataPersistence-Chan-0613

## 프로젝트 목적

"반도체 시료 생산주문관리 시스템(SampleOrderSystem)" 최종 프로젝트에 앞서 진행하는 PoC(Proof of Concept) 저장소.
이 저장소의 목표는 [ConsoleMVC-Chan-0613](../ConsoleMVC-Chan-0613)에서 확정한 `ISampleRepository` /
`IOrderRepository` 인터페이스를 **JSON 파일 기반으로 실제 구현**하고, CRUD가 프로세스를 재시작해도
유지되는(데이터 영속성) 것을 증명하는 것이다.

4개 PoC 저장소가 최종 프로젝트로 통합되는 흐름은 다음과 같다.

```
ConsoleMVC        → 계층 구조 / 인터페이스 확정
DataPersistence    → Repository 인터페이스의 실제 구현체를 JSON 파일 기반으로 제공     (본 저장소)
DataMonitor        → Model(Repository)을 읽어 콘솔에 실시간 표시
DummyDataGenerator → Repository에 테스트 데이터 주입
SampleOrderSystem  → 위 4가지를 조립한 최종본, 기능 명세의 세부 로직을 완성
```

| PoC 항목 | 저장소 | 이 저장소 범위 |
|---|---|---|
| MVC 스켈레톤 코드 | ConsoleMVC-Chan-0613 | ❌ 인터페이스/도메인 모델을 그대로 계승만 함 |
| 데이터 영속성 처리 (JSON) | **DataPersistence-Chan-0613 (본 저장소)** | ✅ 담당 |
| 데이터 모니터링 Tool | DataMonitor-Chan-0613 | ❌ 구현은 아님, 단 Repository의 조회 메서드(`GetAll` 등)를 그대로 소비할 수 있어야 함 |
| Dummy 데이터 생성 Tool | DummyDataGenerator-Chan-0613 | ❌ 구현은 아님, 단 Repository의 `Add(...)`를 그대로 호출할 수 있어야 함 |
| 반도체 시료 생산주문관리 시스템 | SampleOrderSystem-Chan-0613 | ❌ 최종 통합, `main.cpp`의 Repository 생성 두 줄만 교체하면 붙는 수준을 목표로 함 |

이 저장소에서 내리는 설계 결정(파일 구조, 저장 시점, 에러 처리 방식)은 **다른 PoC 및 최종 프로젝트에서
그대로 재사용되는 것을 전제**로 정한다.

## 상위 설계 계승 — ConsoleMVC와 반드시 일치시켜야 하는 것

이 저장소는 ConsoleMVC-Chan-0613이 이미 확정한 아래 요소를 **변경 없이 그대로 재사용**한다. 시그니처나
필드가 바뀌면 최종 프로젝트 통합이 깨지므로, 변경이 필요하면 두 저장소 모두에 반영하고 사유를 커밋
메시지에 남긴다.

- **Repository 인터페이스**: `Model::ISampleRepository`, `Model::IOrderRepository`
  (`Add` / `Update` / `FindById` / `FindByNameContains` 또는 `FindByStatus` / `GetAll`)
- **도메인 모델**: `Model::Sample` (`SampleId`, `Name`, `AvgProductionTime`, `Yield`, `Stock`),
  `Model::Order` (`OrderId`, `SampleId`, `CustomerName`, `Quantity`, `OrderStatus`)
- **`OrderStatus` enum과 문자열 매핑**: `Reserved`/`Producing`/`Confirmed`/`Released`/`Rejected` ↔
  `"RESERVED"`/`"PRODUCING"`/`"CONFIRMED"`/`"RELEASED"`/`"REJECTED"` (JSON에는 항상 대문자 문자열로 저장)
- **필드 ↔ JSON 키 매핑 (camelCase 고정)**
  - Sample → `{ "sampleId": string, "name": string, "avgProductionTime": number, "yield": number, "stock": number }`
  - Order → `{ "orderId": string, "sampleId": string, "customerName": string, "quantity": number, "status": string }`
- **저장 단위**: Repository 전체 컬렉션 하나당 JSON 파일 하나 — `data/samples.json`, `data/orders.json`

> ConsoleMVC의 CLAUDE.md는 작성 시점에 "DataPersistence는 `nlohmann/json` 채택을 전제로 설계한다"고
> 적어 두었으나, 이는 실제 구현 전의 가정이었다. 어제(Poc_JSON) 이미 파싱/직렬화/파일 I/O/경로기반
> CRUD까지 자체 구현한 JSON 라이브러리(`JsonLib`)가 완성되어 있으므로, **이 저장소는 nlohmann/json 대신
> 자체 JsonLib을 채택**한다. 외부 의존성 없이 지금까지의 작업물을 이어서 쓰는 편이 통합 비용이 낮고,
> 과제 평가 기준(Agentic Engineering 전 과정)에도 부합한다.

## JSON 라이브러리 — JsonLib (Poc_JSON에서 이식)

`C:\Users\User\Desktop\CRA\code\Poc_JSON\JsonLib`에 이미 완성되어 있는 라이브러리를 이 저장소의
`Json/` 폴더로 그대로 가져와 사용한다 (수정하지 않고 소비만 함).

- `JsonValue` — null/bool/number/string/array/object DOM. `Object`는 `vector<pair<string, JsonValue>>`로
  키 순서를 보존한다.
- `JsonParser` / `JsonLexer` — 텍스트 → DOM
- `JsonWriter` — DOM → 텍스트 (`WriteOptions::pretty`로 가독성 있는 파일 저장)
- `JsonDocument` — 파일 로드/저장 + 최상위 파사드 (`loadFromFile`, `tryLoadFromFile`, `saveToFile`)
- `JsonPointer` — dot-path 기반 CRUD (`find`/`upsert`/`remove`), 이 PoC에서는 필수는 아니지만 필요 시 사용
- `JsonException` 계열 (`JsonParseException`, `JsonTypeException`, `JsonOutOfRangeException`,
  `JsonIOException`) — Repository 구현체가 이 예외들을 잡아 안전하게 폴백(빈 컬렉션 등)할 수 있어야 한다.

엔티티 ↔ `json::JsonValue` 변환 편의 함수(`Sample::ToJson`/`Sample::FromJson`,
`Order::ToJson`/`Order::FromJson` 또는 자유 함수)를 두어, 직렬화 로직이 Repository 구현체 안에 흩어지지
않도록 한다.

## 아키텍처

```
DataPersistence-Chan-0613/
├── Model/
│   ├── Sample.h / .cpp                      # ConsoleMVC에서 그대로 이식 + ToJson/FromJson 추가
│   ├── Order.h / .cpp                       # ConsoleMVC에서 그대로 이식 + ToJson/FromJson 추가
│   └── Repository/
│       ├── ISampleRepository.h              # ConsoleMVC에서 그대로 이식 (변경 금지)
│       ├── IOrderRepository.h               # ConsoleMVC에서 그대로 이식 (변경 금지)
│       ├── JsonSampleRepository.h / .cpp    # 이 PoC의 핵심 산출물
│       └── JsonOrderRepository.h / .cpp     # 이 PoC의 핵심 산출물
├── Json/                                    # Poc_JSON의 JsonLib 이식 (원본 include/src 구조 그대로, 수정 없이 소비)
│   ├── include/json/
│   │   ├── JsonValue.h, JsonType.h, JsonException.h
│   │   ├── JsonLexer.h, JsonParser.h, JsonWriter.h
│   │   └── JsonDocument.h, JsonPointer.h, JsonUtils.h
│   └── src/
│       └── (각 헤더에 대응하는 .cpp)
├── data/
│   ├── samples.json                         # 실행 중 생성/갱신되는 실제 데이터 파일
│   └── orders.json
├── main.cpp                                 # CRUD 동작을 확인하는 콘솔 데모 (메뉴: Sample/Order 각각 C/R/U/D)
└── CLAUDE.md
```

### 역할 원칙

- **Model**은 파일 시스템을 알지 못한다. `ToJson()`/`FromJson()`은 `json::JsonValue`를 생성/소비할 뿐,
  경로나 파일 입출력에는 관여하지 않는다.
- **Repository 구현체(`JsonSampleRepository`, `JsonOrderRepository`)**가 직렬화 책임과 파일 I/O 책임을
  전담한다. 생성자에서 파일 경로를 받고, 존재하면 로드하여 메모리 캐시(예: `unordered_map`)를 채운다.
- **저장 시점: write-through(즉시 저장)** — `Add`/`Update`가 호출될 때마다 메모리 캐시를 갱신한 뒤
  즉시 `JsonDocument::saveToFile()`로 디스크에 반영한다. 별도의 `Save()`/`Load()` 공개 메서드는 두지
  않는다(ConsoleMVC 인터페이스가 이를 요구하지 않음). 프로그램이 예기치 않게 종료되어도 마지막
  확정 시점까지의 데이터는 유지된다.
- **로드 실패 처리**: 파일이 없으면 빈 컬렉션으로 시작(최초 실행 시나리오). 파일은 있으나 JSON
  문법이 손상된 경우 `JsonParseException`을 잡아 빈 컬렉션으로 폴백하고 콘솔에 경고를 출력한다
  (프로그램을 죽이지 않는다).

## 이번 PoC의 스코프

포함:
- `JsonSampleRepository`, `JsonOrderRepository` — `ISampleRepository`/`IOrderRepository`를 완전히 구현.
  인터페이스에는 `Delete`가 없으므로, 두 구현체 모두에 인터페이스 외 공개 메서드로 `bool Remove(id)`를
  추가해 삭제까지 포함한 전체 CRUD를 제공한다 (다른 PoC/최종 프로젝트가 필요 시 그대로 가져다 쓸 수 있음).
- 파일 저장/로드 왕복(round-trip) 검증: 등록 → 프로세스 재실행 → 동일 데이터 재확인 (실제 실행으로 검증 완료)
- `main.cpp` 콘솔 데모: 시료/주문 각각에 대해 등록/목록/검색(또는 상태별 조회)/수정/삭제 메뉴 제공
- 손상되었거나 존재하지 않는 JSON 파일에 대한 폴백(빈 컬렉션으로 안전하게 시작) 검증

제외 (다른 PoC 저장소의 책임):
- MVC의 View/Controller 계층 (이 저장소는 Repository 계층만 검증)
- 실시간 모니터링 UI, 더미 데이터 자동 생성 로직 자체

## 기술 스택

- 언어: C++20 (`stdcpp20`)
- 빌드: Visual Studio (MSBuild, vcxproj), PlatformToolset v145
  - 로컬 환경에 v145 도구 집합이 없다면 `/p:PlatformToolset=v143`으로 오버라이드해도 동일하게 빌드된다
    (소스가 툴셋 버전에 의존하지 않음을 확인함).
- 대상: Windows Console Application (Win32 / x64, Debug / Release)
- 외부 의존성 없음 — JSON 처리는 자체 구현한 `JsonLib`(Poc_JSON 이식)만 사용
- 소스 파일은 BOM 없는 UTF-8이므로, 한글 리터럴이 포함된 이 저장소의 모든 `ClCompile` 항목에
  `AdditionalOptions`로 `/utf-8`을 지정한다 (없으면 로케일에 따라 문자열 리터럴이 깨져 컴파일 오류가 난다).

## 커밋/문서 관리

- Agentic Engineering 평가 기준(문서 관리, Harness, Test, CleanCode, Commit 이력)을 고려하여 작업 단위로
  의미 있는 커밋을 남긴다.
- 이 파일(CLAUDE.md)은 스코프가 바뀌거나 구조가 변경될 때 함께 갱신한다.
- ConsoleMVC의 인터페이스/도메인 모델을 이식하면서 시그니처를 변경할 경우, 통합 지점이 깨질 수 있으므로
  변경 사유를 커밋 메시지에 명시하고 ConsoleMVC 쪽 CLAUDE.md에도 반영한다.
