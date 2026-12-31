# M26027_MOBILUS_Agribot

<!-- vc-guidelines:start -->
## 파일 보관 규칙 (VC 공통)

이 절은 [vc-guidelines](https://github.com/VC-TREEZE/vc-guidelines)에서 자동으로 넣는다. 여기서 직접 고치지 않는다.

| 무엇 | 어디에 | 버전 관리 방법 |
| --- | --- | --- |
| 코드, 설정, md 원본, 10MB 이하 문서·그림 | Git | Git 이력 |
| 발행한 판: 외부 제출본·취합본, 내부 공유한 설계서 | `artifacts/releases/` → Drive | 파일명에 Rev를 넣어 누적, 덮어쓰지 않음 |
| 로그, 지도, 녹화, CAD, 10MB 초과 파일 | `artifacts/` → Drive | 하지 않음. 날짜 폴더로 추가만 함 |
| 작업일지, 이슈, 주간 리비전, 결정 사항 | `Doc/worklogs/`, `Doc/issues.md`, `Doc/revisions/`, `Doc/decisions.md` | Git 이력 |

- `artifacts/`는 Git에 올리지 않고, Drive의 `github_gdrive/M26027_MOBILUS_Agribot/artifacts/`에 같은 경로로 둔다.
- 발행한 판은 외부·내부 모두 PDF를 함께 만들어 같은 이름으로 둔다.
- Drive에만 있는 발행본과 근거 데이터는 `Doc/artifacts.md` 대장에 적는다.
- 문서 원본은 md로 쓰고, 워드·엑셀·파워포인트는 원본에서 만든다. `_v2`, `_최종` 같은 사본을 만들지 않는다.
- Drive에서는 지우거나 덮어쓰지 않는다. 받을 때는 로컬에 없는 파일만 받는다.
- 개인 토큰·SSH 개인키·개인 비밀번호는 리포에 두지 않는다. 리포 밖 `vc-secrets` 폴더에 두고 Drive `vc-secrets/<사람>/`에 따로 올린다(공유 금지).
- Drive 폴더 링크: vc-guidelines [repos.json](https://github.com/VC-TREEZE/vc-guidelines/blob/main/repos.json)에서 이 리포(`M26027_MOBILUS_Agribot`)의 `driveUrl`을 본다. 링크는 그곳 한 곳에만 둔다.
- Windows(Drive for Desktop): `G:\내 드라이브\github_gdrive\M26027_MOBILUS_Agribot\`
- 전체 지침: [VC 리포 공통 작업 지침](https://github.com/VC-TREEZE/vc-guidelines#readme)
<!-- vc-guidelines:end -->

<!-- recent-updates:start -->
## 최근 업데이트

최근 20건. 전체 이력은 `git log`로 본다.

- 261231 [수정] 조향 부호를 + = 좌회전(ISO 8855)으로 통일 : VCU 내부 · CAN1 MON · CMD · 조향 드라이버 + = 좌, 리모컨 스틱 오른쪽 + 는 VCU 에서 반전 (12-09 반대로 적용된 것 정정) (Claude, 실기 미검증)
- 261231 [작성] Codex · Cursor 등 다른 AI 도구용 AGENTS.md (CLAUDE.md와 같은 규칙, 이력 경로 `Doc/claude/`) (Claude)
- 261231 [작성] BMS DBC 실측판 `M26027_BAT_BMS_SPP121_48V_100Ah_261217.dbc` (12-17 버스 실측 DLC · 주기 100 ms 반영) (TREEZE_PJJ)
- 261231 [작성] 배포용 사용 설명서 묶음 zip과 리모컨 위젯 화면 그림 5장 추가, `Doc/배포_통신_사용설명서/` (TREEZE_PJJ)
- 261231 [작성] 주간 작업 보고서 2종 (12-14 ~ 12-18 엑추에이터 4채널 연동 · VCU 리모컨 제어), `Doc/worklogs/` (Claude)
- 261229 [작성] 오류 코드 넘버링 설계안 (VCU · 제어 입력 · 구동 4 · 조향 4 · BMS), `Doc/261229_M26027_오류코드_넘버링.md` (Claude)
- 261229 [개발] 충전 중 구동 차단 플래그 CHARGE_DRIVE_BLOCK_ENABLE 추가 (기본 꺼짐, 켜면 BMS 충전 중 제어권 None + 위치 고정) (Claude, 실기 미검증)
- 261223 [작성] 배포용 사용 설명서 2종 (CAN1 J1939 명령 · 모니터링, 리모컨 CRSF 송수신 · 버튼 · 위젯), `Doc/배포_통신_사용설명서/` (Claude)
- 261216 [수정] 제로턴 · 셀프 파킹 Steer_Deg 를 4 바퀴 명령 각 절대값 평균으로 (0 대신) (Claude, 실기 미검증)
- 261216 [수정] 조향 최대각을 안쪽 바퀴 30° 에서 대표각 입력 제한 30° 로 정정, Steer_Max_Deg 오프셋 없는 절대값 (Claude, 실기 미검증)
- 261216 [개발] J1939 모니터링 VCU_BULK_STR_ST 에 현재 조향 모드 최대각 Steer_Max_Deg 추가 (제로턴 · 셀프 파킹 = 고정 각) (Claude, 실기 미검증)
- 261216 [수정] 조향 방향 부호 4 채널 반전 (리모컨 우에서 FL 좌회전) (Claude, FL 외 실차 미검증)
- 261216 [개발] 저속 제동 감속 줄이기 : 1.0 → 0.3 m/s 에서 브레이크 감속을 0.5 배까지 (최소 3 m/s², 브레이크 최대 · 명령 끊김 · 밀림 제외) (Claude, 실기 미검증)
- 261216 [수정] 리모컨 % 계산을 실측 최소 172 / 중앙 992 / 최대 1810 으로 (위 끝 99 % 문제), 최대 속도를 S1 다이얼로 (끝 1 · 중앙 3 · 끝 5 m/s) (Claude, 실기 미검증)
- 261216 [수정] 구동 최대 제동전류 0x406C 50 → 70 % (6.00 → 8.40 A, 드라이버 설정 한계 12 A, 내리막 제동력 대비) (Claude, 실기 미검증)
- 261216 [수정] 브레이크 100 % (99 % 이상)는 긴급정지 역토크로 제동, 정지 후 위치 고정은 같음 (내리막 속도 모드 제동 부족 대비) (Claude, 실기 미검증)
- 261215 [수정] 가속 0 관성을 속도 모드 0 지령 + 1.5 m/s²로 변경 (자유 정지 후 브레이크는 드라이버 PWM 상승으로 0.3~0.4 s 늦고 반복 밟기는 제동 안 됨), 브레이크 시작 보강 끔 (Claude, 실기 미검증)
- 261215 [개발] 브레이크 시작 보강 : 속도 모드 확인 후 150 ms 동안 감속도 16 m/s² (무부하 실측 약한 브레이크 시작 지연 0.3~0.4 s, 반복 밟기 대비) (Claude, 실기 미검증)
- 261215 [개발] 브레이크를 속도 모드 0 지령 제동으로 변경 (감속도 0x2007 = 브레이크 % 비례 5~16 m/s², 브레이크 0·가속이면 평소 값), 기어 P·명령 끊김도 같은 제동 후 위치 고정, 긴급정지만 역토크 (Claude, 실기 미검증)
- 261215 [수정] 구동 최대 제동전류 0x406C 50 % (6.00 A, 드라이버 원래 값)로 복귀 (5 %·1 % 시험에서 0.6 A 이하는 감속이 거의 같아 의미 없음), 긴급정지를 역토크 100 % 후 위치 고정으로 변경 (Claude, 실기 미검증)
<!-- recent-updates:end -->
