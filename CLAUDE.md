# M26027 MOBILUS Agribot - AI 작업 지침

이 리포에서 AI(Claude Code 등)로 작업할 때 따르는 규칙이다.

> **세션 시작 시 먼저** `Doc/claude/`의 공통 지침(`*_Claude_공통지침.md`)을 읽고, 이력 목록 · 남은 일과 최근 이력 문서를 확인한 뒤 작업한다 (아래 4절).
VC 공통 지침([vc-guidelines](https://github.com/VC-TREEZE/vc-guidelines) `README.md`, `claude/CLAUDE.md`)을 따르고, 이 리포에만 해당하는 규칙을 아래에 더한다.

## 1. 커밋 · 푸시

- AI로 코드나 문서를 수정하거나 새로 만들면, 작업을 마칠 때 바로 커밋하고 `origin`에 푸시한다(따로 묻지 않음).
- 푸시 전에 `git pull --rebase`로 원격 변경을 먼저 받는다. 충돌이 나면 푸시하지 않고 사용자에게 알린다.
- 내용이 다른 작업은 커밋을 나눈다(예: 펌웨어 / 문서).
- 커밋하지 않는 것: 빌드 산출물(`Debug/`), IDE 개인 설정(`.settings/*sfrview*` 등), 토큰·비밀번호 파일, `artifacts/`.

## 2. 커밋 메시지 (VC 공통 3.2절)

```
261202 [개발] CAN 축별 분리와 J1939 명령·모니터링 적용

- 세부 변경 1
- 세부 변경 2

Co-Authored-By: ...
```

- 제목: `yymmdd [구분] 변경 요약`. 구분은 `[개발]` 기능 추가, `[수정]` 기존 코드·문서·설정 고침, `[작성]` 새 문서. 여러 가지면 `[개발,수정]`.
- 제목은 짧게, 수치·파일 이름·세부 값은 본문 `-` 목록에 쓴다.
- 의미 있는 변경은 같은 커밋에서 `README.md` 맨 아래 "최근 업데이트"도 고친다(VC 공통 3.3절, 최근 20건).

## 3. 파일 보관 (VC 공통 2·4·6절)

- 리포 최상위 `참고코드/`는 개발 참고용으로 로컬에만 둔다(Git·Drive 제외, 개발이 끝나면 삭제).
- Git에 넣지 않는 보관 자료(수신 원본, 로그, 10MB 초과 파일)는 `artifacts/` 아래에 두고 Drive `github_gdrive/M26027_MOBILUS_Agribot/artifacts/`에 같은 경로로 올린다. 목록은 `Doc/artifacts.md`.
- 올리기: `..\vc-guidelines\scripts\gdrive-sync.ps1 push` (파일 500개 이상 폴더는 `<폴더>.dirpack.tar`로 묶어 먼저 올림).
- 이 PC는 `github_gdrive`가 공유 바로가기라 `-DriveRoot 'G:\.shortcut-targets-by-id\1zY_iOk3TznYVa-JcelK5fBZ90DWdfJYW\github_gdrive'`를 붙인다.
- 관리 기록은 `Doc/` 아래(`issues.md`, `decisions.md`, `artifacts.md`, `worklogs/`, `revisions/`).

## 4. Claude 작업 이력 (이 프로젝트 전용)

- 위치 : `Doc/claude/` — 공통 지침 `261208_Claude_공통지침.md` + 작업별 이력 문서 `yymmdd_간단제목.md`.
- 새 세션 : 공통 지침의 이력 목록 · 남은 일 → 관련 이력 문서(최소 최신 1개) → `git log` 순서로 확인 후 진행한다.
- 작업 후 : 요청 내용 · 진행 내용 · 정한 것 · 제한 · 남은 일을 이력 문서에 쓰고, 공통 지침의 이력 목록 · 남은 일을 고쳐 같은 커밋에 넣는다.
- 양식 · 규칙은 공통 지침 2장을 따른다.
