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

- 261209 [개발] 명령 제어 부저(VCU_SYS_CMD Buzzer) 추가, MOBILUS_MON 송신 값 채움 (Bulk / Individual 구분) (Claude, 실기 미검증)
- 261209 [수정] 조향 + = 오른쪽 CMD · MON · DBC 통일, MON 조향 신호 채움, 최대 속도 10 m/s 고정 · 끊김 1000 ms DBC 반영 (Claude)
- 261209 [개발] MOBILUS_CMD 명령 제어 Bulk 처리 (proc_comm.cmd 파싱, 제어권 요청 · EMS, ctrl_cmd_ctrl_bulk) (Claude, 실기 미검증)
- 261209 [수정] 구동 모드 번호를 vcu_drive_mode(0 RPM / 1 Torque) 기준으로 통일 : 리모컨 · J1939 DrvMot_Mode · MON · DBC (TREEZE_PJJ, Claude)
- 261209 [개발] ctrl_mode 리모컨 제어 (조향 모드 · 기어 · P/정지 감속 · SE/정렬 대기 · 제로턴 · 바퀴 속도 비율) (Claude, 실기 미검증)
- 261209 [수정] 리모컨 끊김 · 시작 시 스틱 원시값 초기값을 중심(992)으로 (Claude)
- 261209 [개발] 차량 EMS 버튼(DIO_SP_6) 적용, 부저(DO_RO_1) EMS 우선 · 리모컨 SH (Claude)
- 261209 [개발] ctrl_mode EMS(긴급정지 → 셀프 파킹, 해제 시 복귀) · 정지 시퀀스(브레이크 순차 → 위치 고정) (Claude, 실기 미검증)
- 261209 [개발] sys_control 을 VCU 와 같게 : EMS 눌린 곳 비트(리모컨 · J1939), 제어 권한(리모컨 > J1939 요청 > 없음) (Claude, 실기 미검증)
- 261209 [수정] USER_CMD 데모 수신을 CAN2(테스트 베드)로 이동, 제어 권한 없을 때만 유저 명령 처리 (Claude, 실기 미검증)
- 261209 [수정] 셀프 파킹 바퀴 각을 차량 치수로 계산 (atan(T/L) 50.2°) (Claude)
- 261209 [개발] 조향 동기화 · 아커만 모듈 STR_SYNC (차량 치수, 10 ms 대표각 프로파일 → 아커만 바퀴 각 · 바퀴별 각속도 · 각가감속도, 구동 바퀴 속도 비율) (Claude, 실기 미검증)
- 261209 [개발,수정] 조향 정렬 3°, 정지 = 브레이크 감속, 제로턴 4 m/s, P단 셀프 파킹 자동 전환 제외 (Claude)
- 261209 [수정] 조향 부호 오른쪽 +, 구동 장착 방향 앞/뒤 반대, 제로턴 · 셀프 파킹 각 부호 (Claude)
- 261209 [개발] 조향 전륜 · 후륜 · 역위상 최대 30°, 제로턴 방향 · 바퀴별 기어 (Claude)
- 261209 [개발,수정] 리모컨 키 수정 (SB · 조향 부호 · 가속 불감대), 조향 ±90° · 목표/명령 분리 · 아커만 바이패스 (Claude)
- 261209 [개발] 리모컨 키 매칭 (가속 · 브레이크 · 최대 속도 · 조향, EMS · 제어권 · 기어 · P · 조향 모드), VCU ctrl_mode 분석 (Claude)
- 261209 [수정] proc_comm 미사용 변수 삭제(bat_est_*, remote_key_* 일부), 틀 복원 후 기능 점검 (Claude)
- 261209 [수정] 사용하지 않는 CRSF 표준 텔레메트리 타입 코드 삭제, 구조체 설계는 주석으로 보관 (Claude)
- 261209 [개발] 배터리 BMS SPP121 CAN 수신 적용 (CAN1, 파싱 · proc_comm.bat · J1939 BAT_ST · 통신 상태) (Claude, 실기 미검증)
<!-- recent-updates:end -->
