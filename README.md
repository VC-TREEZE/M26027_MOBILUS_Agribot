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

- 261216 [수정] 브레이크 100 % (99 % 이상)는 긴급정지 역토크로 제동, 정지 후 위치 고정은 같음 (내리막 속도 모드 제동 부족 대비) (Claude, 실기 미검증)
- 261215 [수정] 가속 0 관성을 속도 모드 0 지령 + 1.5 m/s²로 변경 (자유 정지 후 브레이크는 드라이버 PWM 상승으로 0.3~0.4 s 늦고 반복 밟기는 제동 안 됨), 브레이크 시작 보강 끔 (Claude, 실기 미검증)
- 261215 [개발] 브레이크 시작 보강 : 속도 모드 확인 후 150 ms 동안 감속도 16 m/s² (무부하 실측 약한 브레이크 시작 지연 0.3~0.4 s, 반복 밟기 대비) (Claude, 실기 미검증)
- 261215 [개발] 브레이크를 속도 모드 0 지령 제동으로 변경 (감속도 0x2007 = 브레이크 % 비례 5~16 m/s², 브레이크 0·가속이면 평소 값), 기어 P·명령 끊김도 같은 제동 후 위치 고정, 긴급정지만 역토크 (Claude, 실기 미검증)
- 261215 [수정] 구동 최대 제동전류 0x406C 50 % (6.00 A, 드라이버 원래 값)로 복귀 (5 %·1 % 시험에서 0.6 A 이하는 감속이 거의 같아 의미 없음), 긴급정지를 역토크 100 % 후 위치 고정으로 변경 (Claude, 실기 미검증)
- 261215 [수정] 조향 정지 유지 잔진동 수정 (리모컨 조향 스틱 불감대 · 떨림 무시, 조향 위치 유지 불감대) (TREEZE_PJJ)
- 261215 [수정] 조향 원점 완료를 SQ2 눌림만 인정, 원점 명령 거부 재시도 · 원점 중 SQ1 눌림 실패 (SQ1 끝 고정 문제) (Claude, 실기 미검증)
- 261215 [수정] 구동 최대 속도 5 m/s 상한 (무부하 실측 PWM 100 % 최고 속도, 리모컨 최대 10 → 5 m/s) (Claude)
- 261215 [수정] 토크 모드 최대 속도 근처 토크 줄이기 (가다 멈추다 반복) (Claude, 실기 미검증)
- 261215 [수정] 위치 고정 해제는 가속 신호 100 ms 유지 시에만 (리모컨 스틱 중앙 튐) (Claude, 실기 미검증)
- 261215 [수정] 브레이크 앞뒤 흔들림 : 역토크 → 저속 · 위치 정지 시 바로 위치 고정, N 해제 추가 (Claude, 실기 미검증)
- 261215 [수정] 조향 1 개 · 구동 1 개 벤치 검사용 디버깅 모드 (조향 정렬 확인 채널 마스크, 구동 안 되던 문제) (Claude)
- 261214 [수정] MOBILUS_MON 송신 스케줄 20ms / 50·100ms 두 그룹으로 분리 (Claude, 실기 미검증)
- 261214 [수정] 제로턴 최대 속도 4 → 1 m/s (Claude, 실기 미검증)
- 261214 [작성] 고객사 킥오프용 J1939 명령 · 모니터링 인터페이스 문서 (Claude)
- 261211 [수정] 조향 기본 각속도 35 deg/s · 가감속 120 deg/s^2 (Claude)
- 261211 [수정] 차량 EMS 버튼 입력 끔 (입력 플로팅으로 EMS 켜져 조향이 셀프 파킹 각으로 감) (Claude)
- 261211 [수정] 리모컨 채널 번호를 리모컨 기본 Mixes · Mode 1 스틱에 맞춤 (Claude)
- 261210 [작성] 리모컨 · 명령 제어부 통신 흐름 전체 점검 문서 (Claude)
- 261210 [수정] 폴트(HardFault 등) 시 부저 ON 후 정지 (Claude)
<!-- recent-updates:end -->
