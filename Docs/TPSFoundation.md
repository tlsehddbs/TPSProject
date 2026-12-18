# TPS 프로젝트

시작 맵은 `/Game/TPS/Maps/L_Bay07`이다. **Play → Selected Viewport**로 시작한다. 경비 로봇이 3대, 4대, 5대 순서로 등장한다. 3개 웨이브를 넘기면 승리한다. 결과 화면에서 처치 수와 센서 명중 수, 명중률을 확인할 수 있다.

| 입력 | 기능 |
| --- | --- |
| WASD / 마우스 | 카메라 기준 이동 / 시점 회전 |
| 스페이스 / 왼쪽 Shift | 점프 / 누르는 동안 질주 |
| 마우스 왼쪽 / 오른쪽 버튼 | 누르는 동안 연사 / 어깨 시점 정밀 조준 |
| R | 1.2초 동안 18발 충전 |
| P | 일시정지 / 계속하기 |
| Enter | 일시정지 또는 결과 화면에서 다시 시작 |

레거시 축과 액션은 `Config/DefaultInput.ini`에서 편집한다. 플레이어의 이동 속도, 체력, 발사 피해량은 `Content/TPS/Blueprints/BP_TPSPlayer`의 각 컴포넌트에서 조정한다. 헤더는 `Source/TPSProject/Public`, 구현은 `Private` 아래 같은 이름의 하위 폴더에 있다.

기본 피해는 25, 센서 명중 피해는 50이다. 기본 체력 50인 로봇은 센서 한 발 또는 몸통 두 발로 멈춘다. 근접형은 0.7초 예고 후 20 피해를 준다. 원거리형은 경고 시점의 위치를 향해 0.9초 뒤 발사하며, 옆으로 이동하거나 엄폐해서 피할 수 있다. 원거리 피해는 12다.

## HUD와 전투 효과

`BP_NightHUD`는 `Private/UI/NightHUD.cpp`에서 전투 정보, 일시정지, 결과를 그린다. 화면 배경은 투명하며 기본 글자는 흰색이다. 웨이브 번호, 잔여 적 수, 경고, 충전 상태는 주황색(`#FF7D20`)으로 강조한다. 체력 25% 이하 또는 탄약 4발 이하일 때 해당 수치와 막대도 주황색으로 바뀐다.

적 표시는 게임 모드가 각 웨이브에서 생성한 적 목록과 HUD의 카메라 투영 정보를 사용한다. `UNightEffectsSubsystem`은 월드별로 발사 효과를 재사용하고 효과음과 애니메이션 시퀀스를 처음 사용할 때 불러와 보관한다. 레벨을 다시 시작하면 새 월드에서 다시 관리한다.

## 이동 애니메이션

`Content/TPS/Crew`에서 각 캐릭터의 애니메이션 BP를 열고 `AnimGraph → Locomotion`을 더블 클릭하면 상태와 전환 규칙을 편집할 수 있다.

| 캐릭터 | 상태 머신 | 이동 상태에서 재생하는 2D 블렌드 스페이스 |
| --- | --- | --- |
| 플레이어 `SK_Operator` | `Courier/ABP_Courier`의 Idle ↔ GroundMove, JumpRise, Fall | `BS_Courier_Ground`에서 대기 0, 걷기 200, 달리기 450, 질주 650 cm/s |
| 경비 로봇 `SK_Sentry` | `Warden/ABP_Warden`의 Idle ↔ Pursuit | `BS_Warden_Ground`에서 대기 0, 걷기 245, 추격 350 cm/s |

`UTPSPlayerAnimInstance`가 매 프레임 캐릭터 기준 이동 방향을 X축 `Direction`으로, 수평 속도를 Y축 `GroundSpeed`로 전달한다. 정면은 0°, 오른쪽은 +90°, 왼쪽은 −90°다. 45° 간격의 8방향 모션을 사용하며 −180°와 +180°에 같은 후진 모션을 배치했다. 방향별 애니메이션 시퀀스는 각 캐릭터의 `Movement` 폴더에 있다.

속도가 8 cm/s를 넘으면 이동을 시작하고 4 cm/s 이하가 되면 멈춘다. 공중에서 수직 속도가 양수이면 JumpRise, 그 외에는 Fall로 전환한다. 착지하면 GroundMove로 복귀하고 정지한 경우 Idle로 이어진다. 상태 전환 시간은 0.12초다.

플레이어는 이동 포즈 위에 `torso`부터 상체 슬롯을 합성해 발사·충전 중에도 하체가 움직인다. 로봇의 공격·피격은 전신 슬롯에서 재생한다. 조준 상태에서 A·D·S를 눌러 좌우 이동과 후진을 확인할 수 있다.

Blender 5.1에서 `--background --factory-startup --python Tools/Crew/build_crew.py`로 실행하면 `Saved/ShiftCrew`에 기본 FBX 14개가 생성된다. 명령 끝에 `-- --directions-only`를 붙여 별도로 실행하면 플레이어 24개와 로봇 16개의 이동 FBX가 생성된다. 다시 임포트할 때는 각 캐릭터의 기존 스켈레톤을 사용한다.

## 이전 맵

기존 `L_NightShift`는 패널 세 곳을 각각 세 번 맞히고 출구로 탈출하는 이전 모드다.

기존 `Lvl_ThirdPerson`은 이동 테스트에 쓸 수 있다. 미사용 템플릿 입력·BP·변형 샘플과 해당 소스는 프로젝트 루트의 `TemplateBackup`에 원래 경로 구조로 보관했다.
