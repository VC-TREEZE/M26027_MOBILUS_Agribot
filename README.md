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
- Drive 폴더: [github_gdrive/M26027_MOBILUS_Agribot](https://drive.google.com/drive/folders/1jNVK7xu6C7Ea1ZJG722lOqk2e4BMW4zw)
- Windows(Drive for Desktop): `G:\내 드라이브\github_gdrive\M26027_MOBILUS_Agribot\`
- 전체 지침: [VC 리포 공통 작업 지침](https://github.com/VC-TREEZE/vc-guidelines#readme)
<!-- vc-guidelines:end -->

<!-- recent-updates:start -->
## 최근 업데이트

최근 20건. 전체 이력은 `git log`로 본다.

- 261209 [개발,수정] 리모컨 키 수정 (SB · 조향 부호 · 가속 불감대), 조향 ±90° · 목표/명령 분리 · 아커만 바이패스 (Claude)
- 261209 [개발] 리모컨 키 매칭 (가속 · 브레이크 · 최대 속도 · 조향, EMS · 제어권 · 기어 · P · 조향 모드), VCU ctrl_mode 분석 (Claude)
- 261209 [수정] proc_comm 미사용 변수 삭제(bat_est_*, remote_key_* 일부), 틀 복원 후 기능 점검 (Claude)
- 261209 [수정] 사용하지 않는 CRSF 표준 텔레메트리 타입 코드 삭제, 구조체 설계는 주석으로 보관 (Claude)
- 261209 [개발] 배터리 BMS SPP121 CAN 수신 적용 (CAN1, 파싱 · proc_comm.bat · J1939 BAT_ST · 통신 상태) (Claude, 실기 미검증)
- 261209 [작성] 코드 설계 규칙 문서 (틀 · 이름 · CAN · UART · 오류 처리 · 오류 코드 · FailSafe · CANopen) (TREEZE_PJJ)
- 261209 [수정] 파싱 · 송신 · 주기 처리를 기존 틀(타이머 + STEP)로 복원, 리모컨 파싱 재작성, 항목명 이름 정리 (TREEZE_PJJ)
- 261208 [개발,작성] 리모컨 텔레메트리를 CRSF 사용자 타입 0x7F(J1939 MON 7개 메시지, 64 byte, 200 ms)로 변경, Lua · GUI용 프레임 문서 (Claude, 실기 미검증)
- 261208 [수정] J1939 VCU_SYS_ST 재배치 : Alive_Counter 맨 앞, VCU 에러 레벨·번호를 COMMUNICATION_ST 에서 이동 (헤더·DBC) (Claude)
- 261208 [개발] 구동 TPDO2에 출력 PWM(0x2101)·온도(0x210F) 추가, J1939 MON 구동 토크 지령·상전류 신호 채움 (Claude, 실기 미검증)
- 261208 [수정] J1939 모니터링 IMU 통신 상태 신호 주석(IMU 사용 안함, 비트 자리 유지), 매칭 검토 이력 문서 (Claude)
- 261208 [작성] 구동·조향 명령 API 작업 이력 문서(Doc/claude) 추가 (Claude)
- 261208 [작성] 프로젝트 전용 Claude 공통 지침·작업 이력 문서(Doc/claude) 추가, 세션 시작 시 확인 규칙 (Claude)
- 261208 [개발,수정] UART 1초 무수신 감시·수신 시작 시 플러시 추가(M26016 Serial 보완 적용), 리모컨 텔레메트리 송신 간격 50ms (Claude, 실기 미검증)
- 261208 [개발] 리모컨(CRSF) 텔레메트리 송신 구조 추가 : 송신 구조체·패킷 생성 함수, LPUART1 DMA 10ms 간격 순환 송신 (값 입력 전, Claude, 실기 미검증)
- 261208 [개발] 리모컨(CRSF) 수신 파싱 추가 : 500ms 무수신 판정, 스틱·스위치·다이얼 값을 proc_comm.rmt 에 정리 (Claude, 실기 미검증)
- 261208 [개발,수정] 구동·조향 명령 API 함수화(주행 속도/토크 모드·제동·긴급정지·해제·FailSafe 정상정지 / 조향 각·원점·스트로크·가감속, 명령 조건 내장), 토크 램프·명령 끊김 제동, USER_CMD API 전환 (Claude, 실기 미검증)
- 261208 [개발,수정] 구동모터 채널별 기어 부호·브레이크 후 절대 위치 고정·고정 해제 확인·정상정지/긴급정지 시퀀스 분리 (Claude, 실기 미검증)
- 261204 [작성] 구동모터 현재 상태와 11/30~12/04 Git 개발 이력 정리 (Codex)
- 261204 [개발,수정] 구동모터 초기 최대속도 SDO 수정 및 상대 위치 제어·0 입력 자리 유지 추가 (Codex, 실기 미검증)
<!-- recent-updates:end -->
