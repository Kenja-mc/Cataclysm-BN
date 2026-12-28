# 카타클리즘: 밝은 밤

> **이 저장소는 오버홀 포크입니다.** WASD 조작과 마우스 타일 선택, 날씨·무기·신체 패널을 갖춘 모던한
> 터미널 디자인, 루팅 구역 대신 쓰는 테라리아식 빠른 쌓기, 겹칠 수 있는 아이템 변형 등 잡일을
> 줄이는 변경이 더해졌습니다. [OVERHAUL.md](./OVERHAUL.md),
> [스크린샷](./docs/fork/feature-screenshots.md),
> [변경 기록](./CHANGELOG-OVERHAUL.md)을 참고하세요.

<header align="center">
  <a><img src="docs/en/contribute/img/readme-title.png" title="우측 위부터 시계방향으로 Chaosvolt (x2), ExecutorBill, scarf005의 스크린샷"></a>

[![en][icon-en]][en] [![ko][icon-ko]][ko] [![ja][icon-ja]][ja]

</header>

[en]: ./README.md
[icon-en]: https://img.shields.io/badge/lang-en-red?style=flat-square
[ko]: ./README.ko.md
[icon-ko]: https://img.shields.io/badge/lang-ko-orange?style=flat-square
[ja]: ./README.ja.md
[icon-ja]: https://img.shields.io/badge/lang-ja-green?style=flat-square

카타클리즘: 밝은 밤은 포스트 아포칼립스 세계에서 벌어지는 공상과학 로그라이크입니다.

"좀비 게임"이라 불리기도 하지만, 그뿐만이 아닙니다. 험난하고, 절차적으로 생성되는 세계에서
살아남아야 합니다. 이제는 죽어버린 문명의 잔해를 뒤져 음식, 장비, 운이 좋다면 연료가 가득 찬 차량을
찾아 탈출하세요.

좀비, 거대 곤충, 킬러 로봇, 더 이상하고 치명적인 것들, 그리고 당신이 가진 것을 노리는 이들까지,
강력한 괴물들과 싸우거나 도망치세요.

카타클리즘을 멈출 방법을 찾거나.... 가장 강력한 괴물 중 하나가 되세요.

> 카타클리즘: 밝은 밤(Cataclysm: Bright Nights)은 카타클리즘: 어두운 나날(Cataclysm: Dark Days
> Ahead)의 포크입니다. [위키](https://docs.cataclysmbn.org/ko/game/changelog/)에서 어떤 차이가
> 있는지 확인하세요.

## 다운로드

이 포크는 [Bright Nights Overhaul 릴리스][fork-releases]에서 내려받을 수 있습니다.
메인테이너가 포크 릴리스를 게시하면 첫 다운로드가 표시됩니다.

| 플랫폼         | 파일                                    |
| -------------- | --------------------------------------- |
| Windows 64비트 | `BrightNightsOverhaul-windows-x64.zip`  |
| Linux 64비트   | `BrightNightsOverhaul-linux-x64.tar.gz` |

Windows에서는 zip의 압축을 풀고 `Launch Bright Nights.bat`을 실행하세요. 새 버전을 알려 주고
세이브와 설정을 유지합니다. 자세한 내용은 [설치 및 업데이트 안내](docs/fork/playing.md)를
참고하세요. 메인테이너는 [릴리스 안내](docs/fork/releasing.md)를 따릅니다.

업스트림 Bright Nights 릴리스와 Flatpak 패키지, 서드파티 런처에는 이 포크의 변경 사항이
포함되어 있지 않습니다.

### 소스 코드

[![Source Code][source-badge]][source] [![Zip Archive][clone-badge]][clone]

[fork-releases]: https://github.com/Kenja-mc/Cataclysm-BN/releases/latest
[source]: https://github.com/Kenja-mc/Cataclysm-BN/archive/refs/heads/main.zip "이 포크의 소스 코드를 내려받기"
[source-badge]: https://img.shields.io/badge/ZIP%20아카이브로%20내려받기-black?style=for-the-badge&logo=github
[clone]: https://github.com/Kenja-mc/Cataclysm-BN/ "이 포크를 클론"
[clone-badge]: https://img.shields.io/badge/저장소에서%20클론하기-black?style=for-the-badge&logo=github

## 빌드하기

- [makefile](docs/en/dev/guides/building/makefile.md)로 빌드하기: Linux, macOS,
  BSD를 지원합니다.
- [MSYS2](docs/en/dev/building/cmake.md#windows-environment-msys2)
- [vcpkjg](docs/en/dev/building/vs_vcpkg.md)
- [cmake](docs/en/dev/building/cmake.md)

자세한 내용은 [공식 문서](https://docs.cataclysmbn.org/dev/building/cmake.html)를
참고해주세요.

## 기여하기

> 카타클리즘: 밝은 밤은 크리에이티브 커먼즈 저작자표시-동일조건변경허락 3.0 라이선스로 개발되고
> 있습니다. 소스 코드와 게임 내용물은 어떠한 목적으로든 사용, 수정, 재배포가 가능합니다. 자세한
> 내용은 <http://creativecommons.org/licenses/by-sa/3.0/>를 참고하세요. 일부 코드는 프로젝트와 함께
> 배포되지만, 다른 소프트웨어 라이선스에 따라 배포됩니다. 다른 소프트웨어 라이선스에 따라 배포되는
> 파일들은 각 파일에 라이선스 공지가 포함되어 있습니다.

[공식 사이트](https://docs.cataclysmbn.org/ko/contribute/contributing/)에서 자세한 내용을 확인할 수
있습니다.

## 공식 사이트

게임플레이 및 개발 가이드는 [doc](./docs/) 디렉토리에 마크다운으로 작성되어
있습니다. 또는

- [공식 문서 사이트](https://docs.cataclysmbn.org/ko/)를 방문하거나
- [로컬에서 사이트를 빌드하고 실행](./docs/en/contribute/docs.md)할 수 있습니다.

## 커뮤니티

[![공식 문서](https://img.shields.io/badge/Docs-LightGray?style=for-the-badge&logo=astro)][docs]
[![Discussions](https://img.shields.io/badge/포럼에서%20토론하기-black?style=for-the-badge&logo=github)][discussion]
[![Discord](https://img.shields.io/discord/830879262763909202?style=for-the-badge&logo=discord&label=공식%20디스코드%20서버)][discord]
[![Discussions](https://img.shields.io/badge/CDDA%20모딩%20커뮤니티-green?style=for-the-badge&logo=discord)][modding]

[discussion]: https://github.com/cataclysmbn/cataclysm-BN/discussions
[discord]: https://discord.gg/XW7XhXuZ89
[modding]: https://discord.gg/B5q4XCa "비공식 DDA모딩 커뮤니티에도 BN 채널이 있습니다."
[docs]: https://docs.cataclysmbn.org "공식 BN 개발문서"

## 자주 묻는 질문

#### 튜토리얼이 있나요?

메인 메뉴의 **Special** 메뉴에서 찾을 수 있습니다. (코드 변경으로 인해 튜토리얼이 작동하지 않을 수
있습니다.) 게임 내에서도 `?` 키를 눌러 도움 메뉴에 접근할 수 있습니다.

#### 단축키를 어떻게 바꾸나요?

`?` 키를 누르고 `1` 키를 눌러 전체 단축키 목록을 확인할 수 있습니다. `+` 키를 눌러 단축키를 추가할
수 있고, `a-w` 키를 눌러 해당 행동을 선택한 후, 할당할 키를 누르면 됩니다.

#### 새 세계를 어떻게 시작하나요?

**World** 메뉴에서 새 세계를 생성할 수 있습니다. **Create World**를 선택하세요.

#### 버그를 발견했어요. 어떻게 해야 하나요?

디버그 메뉴에서
[버그 리포트](https://github.com/cataclysmbn/cataclysm-BN/issues/new?template=bug_report.yml)를
제출할 수 있습니다.

게임 내에서 `Submit a bug report on github`를 실행하여 이슈를 제출할 수 있습니다.

|      1. 옵션 (ESC) -> 디버그 메뉴 (a)       |                 2. 정보 (i)                 |
| :-----------------------------------------: | :-----------------------------------------: |
| ![](docs/en/contribute/img/readme-bug1.png) | ![](docs/en/contribute/img/readme-bug2.png) |
|           3. 버그 리포트 제출 (U)           |          4. 이슈 링크가 생성됩니다          |
| ![](docs/en/contribute/img/readme-bug3.png) | ![](docs/en/contribute/img/readme-bug4.png) |

`버전 및 환경 설정(Version and configuration)` 항목이 채워진 이슈가 브라우저에서 열립니다.

#### 제안을 하고 싶어요. 어떻게 해야 하나요?

[토론 페이지](https://github.com/cataclysmbn/cataclysm-BN/discussions/categories/ideas)에서
아이디어를 제안할 수 있습니다. 새 기능, 포팅 요청, 모드 아이디어, 무엇이든지요!
