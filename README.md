# DataPersistence-Chan-0613

반도체 시료 생산주문관리 시스템(SampleOrderSystem) 본 프로젝트에 앞서 진행하는 **데이터 영속성 처리 PoC**입니다.
ConsoleMVC-Chan-0613 저장소에서 확정한 `ISampleRepository` / `IOrderRepository` 인터페이스를
**JSON 파일 기반으로 실제 구현**하고, CRUD와 함께 프로세스를 재시작해도 데이터가 유지되는(데이터 영속성) 것을
검증하는 C++20 콘솔 애플리케이션입니다.

## 이 저장소의 위치

과제는 아래 5개 저장소로 나뉘어 있으며, 이 저장소는 그중 **데이터 영속성 처리(JSON)**를 담당합니다.

| PoC 항목 | 저장소 | 비고 |
|---|---|---|
| MVC 스켈레톤 코드 | ConsoleMVC-Chan-0613 | Repository 인터페이스 / 도메인 모델 확정 |
| 데이터 영속성 처리 (JSON) | **DataPersistence-Chan-0613 (본 저장소)** | ConsoleMVC의 인터페이스를 JSON 구현체로 대체 |
| 데이터 모니터링 Tool | DataMonitor-Chan-0613 | 이 저장소의 Repository 조회 메서드(`GetAll` 등)를 재사용 |
| Dummy 데이터 생성 Tool | DummyDataGenerator-Chan-0613 | 이 저장소의 Repository 등록 메서드(`Add`)를 재사용 |
| 반도체 시료 생산주문관리 시스템 | SampleOrderSystem-Chan-0613 | 위 4가지를 조립한 최종 프로젝트 |

이 저장소는 ConsoleMVC의 Repository 인터페이스와 도메인 모델(`Sample`, `Order`)을 변경 없이 그대로 이식하고,
그 자리에 JSON 파일 기반 구현체(`JsonSampleRepository`, `JsonOrderRepository`)를 채워 넣습니다. 자세한 설계
배경과 다른 PoC와의 연계 규약은 [CLAUDE.md](./CLAUDE.md)를 참고하세요.

## 주요 기능

콘솔 메인 메뉴에서 시료/주문 각각에 대해 CRUD 전체를 수행할 수 있습니다.

| 메뉴 | 기능 |
|---|---|
| 1. 시료 관리 | 등록(Create) / 목록 조회(Read) / 이름 검색(Read) / 재고 수정(Update) / 삭제(Delete) |
| 2. 주문 관리 | 접수(Create) / 전체 목록(Read) / 상태별 조회(Read) / 상태 변경(Update) / 삭제(Delete) |

모든 변경 작업(등록/수정/삭제)은 즉시 `data/samples.json`, `data/orders.json`에 저장되며, 프로그램을
재시작해도 마지막 상태가 그대로 로드됩니다.

## JSON 라이브러리

JSON 파싱/직렬화/파일 입출력에는 외부 라이브러리(nlohmann/json 등) 대신, 하루 전 별도로 완성해 둔
자체 JSON 라이브러리 **JsonLib**(Poc_JSON 저장소에서 이식)을 그대로 재사용합니다.
`JsonValue`(DOM) → `JsonParser`/`JsonWriter`(파싱/직렬화) → `JsonDocument`(파일 I/O 파사드) 구조로,
경로 기반 CRUD(`find`/`upsert`/`remove`)까지 지원합니다. 채택 배경은 [CLAUDE.md](./CLAUDE.md)에 정리했습니다.

## 아키텍처

```
DataPersistence-Chan-0613/
├── Model/
│   ├── Sample.h / .cpp                      # ConsoleMVC에서 이식 + ToJson/FromJson 추가
│   ├── Order.h / .cpp                       # ConsoleMVC에서 이식 + ToJson/FromJson 추가
│   └── Repository/
│       ├── ISampleRepository.h / IOrderRepository.h        # 인터페이스 (변경 없이 이식)
│       └── JsonSampleRepository / JsonOrderRepository       # JSON 파일 기반 구현체 (본 PoC의 핵심 산출물)
├── Json/                                    # JsonLib 이식 (include/json, src — 원본 구조 그대로, 수정 없음)
├── data/
│   ├── samples.json                         # 실행 중 생성/갱신되는 실제 데이터 파일
│   └── orders.json
└── main.cpp                                 # 시료/주문 CRUD 콘솔 데모
```

- **Model**은 파일 시스템을 알지 못합니다. `ToJson()`/`FromJson()`은 `json::JsonValue`를 생성/소비할 뿐,
  파일 경로나 입출력에는 관여하지 않습니다.
- **Repository 구현체**가 직렬화와 파일 I/O 책임을 전담합니다. 저장 정책은 **write-through**(즉시 저장)로,
  `Add`/`Update`/`Remove`가 호출될 때마다 메모리 캐시를 갱신한 뒤 즉시 파일 전체를 다시 씁니다.
- 파일이 없으면(최초 실행) 빈 컬렉션으로 시작하고, JSON 문법이 손상된 경우에도 프로그램을 죽이지 않고
  빈 컬렉션으로 안전하게 폴백합니다.

## 필드 ↔ JSON 키 매핑

| 엔티티 | JSON 스키마 |
|---|---|
| Sample | `{ "sampleId": string, "name": string, "avgProductionTime": number, "yield": number, "stock": number }` |
| Order | `{ "orderId": string, "sampleId": string, "customerName": string, "quantity": number, "status": string }` |

`status`는 `OrderStatus` enum을 `"RESERVED"`/`"PRODUCING"`/`"CONFIRMED"`/`"RELEASED"`/`"REJECTED"` 문자열로
직렬화하여, JSON 파일만 봐도 상태를 바로 식별할 수 있습니다.

## 기술 스택

- C++20 (`stdcpp20`)
- Visual Studio / MSBuild (`vcxproj`), Windows Console Application (Win32 / x64, Debug / Release)
- 외부 의존성 없음 — JSON 처리는 자체 구현한 JsonLib만 사용

## 빌드 및 실행

### Visual Studio

1. `DataPersistence-Chan-0613.slnx`를 Visual Studio 2022로 엽니다.
2. 구성/플랫폼을 선택 후 빌드(Ctrl+Shift+B) → 실행(F5 또는 Ctrl+F5)합니다.
   - 프로젝트의 `PlatformToolset`이 로컬에 설치된 버전과 다르면, 솔루션 우클릭 → **솔루션 대상 변경**으로 맞춰주세요.

### 명령줄(MSBuild)

```powershell
& "C:\Program Files\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\MSBuild.exe" `
  DataPersistence-Chan-0613\DataPersistence-Chan-0613.vcxproj /p:Configuration=Debug /p:Platform=x64

.\DataPersistence-Chan-0613\x64\Debug\DataPersistence-Chan-0613.exe
```

> 소스 파일은 한글 주석/리터럴을 포함하므로 컴파일 시 `/utf-8` 옵션이 필요합니다(프로젝트 설정에 이미 반영됨).
> 로컬에 `PlatformToolset`(v145)이 없다면 `/p:PlatformToolset=v143`으로 오버라이드해도 동일하게 빌드됩니다.

## 스코프 (이번 PoC 기준)

포함:
- `JsonSampleRepository`, `JsonOrderRepository` — `ISampleRepository`/`IOrderRepository`의 완전한 구현
  (인터페이스 외 `Remove()`를 추가해 Create/Read/Update/Delete 전체를 지원)
- 파일 저장/로드 왕복(round-trip) 검증 — 등록 → 재실행 → 동일 데이터 재확인
- 손상되었거나 존재하지 않는 JSON 파일에 대한 안전한 폴백
- 시료/주문 CRUD를 직접 확인할 수 있는 콘솔 데모(`main.cpp`)

제외 (다른 PoC 저장소의 책임):
- MVC의 View/Controller 계층 (Repository 계층만 검증)
- 실시간 모니터링 UI, 더미 데이터 자동 생성 로직 자체

자세한 설계 원칙과 각 PoC 간 통합 접점은 [CLAUDE.md](./CLAUDE.md)에 정리되어 있습니다.
