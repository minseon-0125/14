//
//  main.c
//  SMMarble
//
//  Created by Juyeop Kim on 2023/11/05.
//

#include <time.h>
#include <string.h>
#include "smm_object.h"
#include "smm_database.h"
#include "smm_common.h"

#define BOARDFILEPATH "marbleBoardConfig.txt"
#define FOODFILEPATH "marbleFoodConfig.txt"
#define FESTFILEPATH "marbleFestivalConfig.txt"


//board configuration parameters
static int board_nr;
static int food_nr;
static int festival_nr;
static int player_nr;

#if 0
static int player_credit[MAX_PLAYER];
static int player_energy[MAX_PLAYER];
static int player_position[MAX_PLAYER];
static char player_name[MAX_PLAYER][MAX_CHARNAME];
#endif

typedef struct {
    int credit;
    int energy;
    int position;
    char name[MAX_CHARNAME];
    int isGraduate;
    int isExperiment;   //[추가] 실험중 상태 (1 : 실험중)
    int expThreshold;   //[추가] 실험 성공 기준값 (주사위 눈 범위에서 랜덤)
} smm_player_t;

//[수정] 배열 이름 player -> smm_player
//       (함수 매개변수 int player 와 이름이 같아서 함수 안에서 배열을 쓸 수 없었음)
//[수정] static 추가 : 다른 파일과 전역 변수 공유 금지 규칙
static smm_player_t smm_player[MAX_PLAYER];


//function prototypes
#if 0
int isGraduated(void); //check if any player is graduated
void generatePlayers(int n, int initEnergy); //generate a new player
void printGrades(int player); //print grade history of the player
void goForward(int player, int step); //make player go "step" steps on the board (check if player is graduated)
void printPlayerStatus(void); //print all player status at the beginning of each turn
float calcAverageGrade(int player); //calculate average grade of the player
smmGrade_e takeLecture(int player, char *lectureName, int credit); //take the lecture (insert a grade of the player)
void* findGrade(int player, char *lectureName); //find the grade from the player's grade history
void printGrades(int player); //print all the grade history of the player
#endif


//[추가] 입력 버퍼 비우기 (fflush(stdin) 대신 사용 - fflush(stdin)은 C 표준에서 정의되지 않은 동작)
void clearBuffer(void)
{
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF);
}

//[추가] 아무 키나 누를 때까지 대기
void pressAnyKey(void)
{
    int c = getchar();
    if (c != '\n' && c != EOF)
        clearBuffer();
}


void generatePlayers(int n, int initEnergy)
{
    int i;

    for (i=0;i<n;i++)
    {
        printf("%i'th player name:", i);    //[수정] %i 에 대응하는 인자 i 누락
        scanf("%s", &smm_player[i].name[0]);
        clearBuffer();                      //[추가] 이름 입력 후 남은 엔터 제거
        smm_player[i].credit = 0;
        smm_player[i].energy = initEnergy;
        smm_player[i].position =0;
        smm_player[i].isGraduate=0;
        smm_player[i].isExperiment=0;       //[추가]
        smm_player[i].expThreshold=0;       //[추가]
    }
}


//[추가] 졸업한 플레이어가 있는지 확인
int isGraduated(void)
{
    int i;
    for (i=0;i<player_nr;i++)
    {
        if (smm_player[i].isGraduate == 1)
            return 1;
    }
    return 0;
}


//[추가] 턴 시작 시 모든 플레이어 상태 출력 (위치, 실험중 상태, 누적 학점, 현재 에너지)
void printPlayerStatus(void)
{
    int i;
    void* nodePtr;

    printf("\n========================= PLAYER STATUS =========================\n");
    for (i=0;i<player_nr;i++)
    {
        nodePtr = smmdb_getData(LISTNO_NODE, smm_player[i].position);
        printf("%s : position %i(%s), %s, credit %i, energy %i\n",
               smm_player[i].name,
               smm_player[i].position, smmObj_getNodeGradeName(nodePtr),
               smm_player[i].isExperiment ? "experiment" : "not in experiment",
               smm_player[i].credit,
               smm_player[i].energy);
    }
    printf("=================================================================\n");
}


//[추가] 플레이어의 수강 이력에서 강의 찾기 (없으면 NULL)
void* findGrade(int player, char *lectureName)
{
    int i;
    void* gradePtr;

    for (i=0;i<smmdb_len(LISTNO_OFFSET_GRADE+player);i++)
    {
        gradePtr = smmdb_getData(LISTNO_OFFSET_GRADE+player, i);
        if (strcmp(smmObj_getNodeGradeName(gradePtr), lectureName) == 0)
            return gradePtr;
    }
    return NULL;
}


//[수정] 플레이어 전체 학점 출력 -> 해당 플레이어의 수강 이력(강의 이름, 학점, 성적) 출력
void printGrades(int player)
{
   int i;
   void* gradePtr;

    printf("\n----- %s's grade history -----\n", smm_player[player].name);
    for (i=0;i<smmdb_len(LISTNO_OFFSET_GRADE+player);i++)
    {
        gradePtr = smmdb_getData(LISTNO_OFFSET_GRADE+player, i);
        printf("%s, credit : %i, grade : %s\n",
               smmObj_getNodeGradeName(gradePtr),
               smmObj_getNodeGradeCredit(gradePtr),
               smmObj_getGradeName(smmObj_getNodeGradeGrade(gradePtr)));
    }
    printf("total credit : %i\n", smm_player[player].credit);
    printf("------------------------------\n");
}

void goForward(int player, int step)
{
    int i;
    void* nodePtr;

    for (i=0;i<step;i++)
    {
        smm_player[player].position = (smm_player[player].position +1)%board_nr;   //[수정] player_position -> 구조체 멤버
        nodePtr = smmdb_getData(LISTNO_NODE, smm_player[player].position);
        printf("%s->", smmObj_getNodeGradeName(nodePtr));   //[수정] 괄호 누락 + 객체 포인터 기반 get 함수 사용

        //[추가] 집 노드를 지나가거나 도착할 때
        if (smmObj_getNodeGradeType(nodePtr) == SMMNODE_TYPE_HOME)
        {
            //졸업 학점 이상 이수하고 집으로 이동하면 즉시 종료
            if (smm_player[player].credit >= GRADUATE_CREDIT)
            {
                smm_player[player].isGraduate = 1;
                printf("\n%s arrived home with %i credits!\n", smm_player[player].name, smm_player[player].credit);
                return;
            }
            //지나가는 순간 보충 에너지만큼 충전
            smm_player[player].energy += smmObj_getNodeGradeEnergy(nodePtr);
            printf("(energy +%i -> %i)->", smmObj_getNodeGradeEnergy(nodePtr), smm_player[player].energy);
        }
    }
   // player_position[player] += step;
   printf("\n");
}


int rolldie(int player)
{
    char c;
    printf(" Press any key to roll a die (press g to see grade): ");
    c = getchar();
    if (c != '\n')          //[수정] fflush(stdin) -> clearBuffer()
        clearBuffer();

    //[수정] #if 0 해제 : g 를 누르면 성적 출력
    if (c == 'g')
        printGrades(player);

    return (rand()%MAX_DIE + 1);
}


//[추가] 실험중인 플레이어의 턴 : 주사위를 굴려 기준값 이상이면 실험 종료
void doExperiment(int player)
{
    int die_result;
    void* nodePtr = smmdb_getData(LISTNO_NODE, smm_player[player].position);   //실험실 노드

    printf("%s is in experiment (success if die >= %i).\n", smm_player[player].name, smm_player[player].expThreshold);
    die_result = rolldie(player);

    //실험 시도마다 소요 에너지만큼 소요 (음수가 될 수 있음)
    smm_player[player].energy -= smmObj_getNodeGradeEnergy(nodePtr);
    printf("die result : %i, energy -%i -> %i\n", die_result,
           smmObj_getNodeGradeEnergy(nodePtr), smm_player[player].energy);

    if (die_result >= smm_player[player].expThreshold)
    {
        smm_player[player].isExperiment = 0;
        printf("Experiment success! %s can move from the next turn.\n", smm_player[player].name);
    }
    else
    {
        printf("Experiment failed... %s stays in the laboratory.\n", smm_player[player].name);
    }
}


//action code when a player stays at a node
void actionNode(int player)
{
    //[추가] 현재 칸 정보를 linked list 에서 꺼냄
    void* nodePtr = smmdb_getData(LISTNO_NODE, smm_player[player].position);
    int type = smmObj_getNodeGradeType(nodePtr); //지금 플레이어가 있는 칸의 유형
    char* name = smmObj_getNodeGradeName(nodePtr);
    int credit = smmObj_getNodeGradeCredit(nodePtr);
    int energy = smmObj_getNodeGradeEnergy(nodePtr);
    int grade;

    printf("--> %s is at %s (%s)\n", smm_player[player].name, name, smmObj_getNodeName(type));

    switch(type)
    {
        //case lecture:
        case SMMNODE_TYPE_LECTURE:
        {
            void* nodePtr;
            char answer[MAX_CHARNAME];

            //[추가] 이전에 들은 강의인지, 에너지가 충분한지 확인
            if (findGrade(player, name) != NULL)
            {
                printf("%s already took %s.\n", smm_player[player].name, name);
                break;
            }
            if (smm_player[player].energy < energy)
            {
                printf("Not enough energy to take %s (needed %i, current %i).\n", name, energy, smm_player[player].energy);
                break;
            }

            //[추가] 수강 / 드랍 선택
            do
            {
                printf("Lecture %s (credit %i, energy %i) : take(y) or drop(n)? ", name, credit, energy);
                scanf("%s", answer);
                clearBuffer();
            } while (answer[0] != 'y' && answer[0] != 'n');

            if (answer[0] == 'n')
            {
                printf("%s dropped %s.\n", smm_player[player].name, name);
                break;
            }

            grade = rand()%MAX_GRADE;   //[추가] A+ ~ C- 중 랜덤
            //store the parameter set
            nodePtr = smmObj_genNodeGradeObj(name, type, credit, energy, grade);
            if (smmdb_addTail(LISTNO_OFFSET_GRADE+player, nodePtr) != 0)
            {
                printf("[ERROR] failed to store the grade!\n");
                exit(-1);
            }
            smm_player[player].credit += credit;
            smm_player[player].energy -= energy;
            printf("%s took %s : grade %s (credit %i, energy %i)\n", smm_player[player].name, name,
                   smmObj_getGradeName(grade), smm_player[player].credit, smm_player[player].energy);
            break;      //[수정] break 누락 (default 로 넘어감)
        }

        //[추가] 식당 : 보충 에너지만큼 더함
        case SMMNODE_TYPE_RESTAURANT:
            smm_player[player].energy += energy;
            printf("Let's eat! energy +%i -> %i\n", energy, smm_player[player].energy);
            break;

        //[추가] 실험실 : 실험중이 아니면 아무 일 없음 (실험은 doExperiment 에서 처리)
        case SMMNODE_TYPE_LABORATORY:
            printf("This is the laboratory. Nothing happens (not in experiment).\n");
            break;

        //[추가] 집 : 에너지 충전은 goForward 에서 지나가는 순간 처리
        case SMMNODE_TYPE_HOME:
            printf("Home sweet home.\n");
            break;

        //[추가] 실험 : 실험중 상태로 전환하고 실험실로 이동
        case SMMNODE_TYPE_GOTOLAB:
        {
            int i;
            for (i=0;i<board_nr;i++)
            {
                if (smmObj_getNodeGradeType(smmdb_getData(LISTNO_NODE, i)) == SMMNODE_TYPE_LABORATORY)
                    break;
            }
            if (i == board_nr)
            {
                printf("[ERROR] there is no laboratory node on the board!\n");
                break;
            }
            smm_player[player].position = i;
            smm_player[player].isExperiment = 1;
            smm_player[player].expThreshold = rand()%MAX_DIE + 1;
            printf("Experiment time! %s moves to %s. (success value : %i)\n", smm_player[player].name,
                   smmObj_getNodeGradeName(smmdb_getData(LISTNO_NODE, i)), smm_player[player].expThreshold);
            break;
        }

        //[추가] 보충 찬스 : 음식카드 랜덤 1장 -> 에너지 보충
        case SMMNODE_TYPE_FOODCHANCE:
        {
            void* cardPtr;
            printf("Food chance! Press any key to pick a food card: ");
            pressAnyKey();
            cardPtr = smmdb_getData(LISTNO_FOODCARD, rand()%food_nr);
            smm_player[player].energy += smmObj_getNodeGradeEnergy(cardPtr);
            printf("%s picked %s! energy %+i -> %i\n", smm_player[player].name, smmObj_getNodeGradeName(cardPtr),
                   smmObj_getNodeGradeEnergy(cardPtr), smm_player[player].energy);
            break;
        }

        //[추가] 축제 : 축제카드 랜덤 1장 -> 미션 수행
        case SMMNODE_TYPE_FESTIVAL:
        {
            void* cardPtr;
            printf("Festival time! Press any key to pick a festival card: ");
            pressAnyKey();
            cardPtr = smmdb_getData(LISTNO_FESTCARD, rand()%festival_nr);
            printf("MISSION : %s\n", smmObj_getNodeGradeName(cardPtr));
            printf("Press any key when the mission is completed: ");
            pressAnyKey();
            break;
        }

        default:
            break;
    }
}



int main(int argc, const char * argv[]) {

    FILE* fp;
    char name[MAX_CHARNAME];
    int type;
    int credit;
    int energy;
    int turn = 0;       //[수정] pos -> turn (위치는 플레이어마다 구조체에 저장, 여기선 현재 차례 번호)
    int i;

    board_nr = 0;
    food_nr = 0;
    festival_nr = 0;

    srand(time(NULL));



    //1. import parameters ---------------------------------------------------------------------------------
    //1-1. boardConfig
    if ((fp = fopen(BOARDFILEPATH,"r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", BOARDFILEPATH);
        getchar();
        return -1;
    }

    printf("Reading board component......\n");
    while (4 == fscanf(fp, "%s %i %i %i", name, &type, &credit, &energy)) //read a node parameter set
    {
        void* nodePtr;
        //store the parameter set
        nodePtr = smmObj_genNodeGradeObj(name, type, credit, energy, 0);
        if (smmdb_addTail(LISTNO_NODE, nodePtr) != 0)     //[추가] 저장 실패 처리
        {
            fclose(fp);
            return -1;
        }
        printf("=> %i. %s (%s), credit %i, energy %i\n", board_nr, name, smmObj_getNodeName(type), credit, energy);
        board_nr++;     //[추가] 노드 개수 카운트 누락
    }
    fclose(fp);
    printf("Total number of board nodes : %i\n", board_nr);


    //[수정] 미완성 '#if' 제거 (조건 없는 #if 는 컴파일 에러)
    //2. food card config
    if ((fp = fopen(FOODFILEPATH,"r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", FOODFILEPATH);
        return -1;
    }

    printf("\n\nReading food card component......\n");
    while (2 == fscanf(fp, "%s %i", name, &energy)) //read a food parameter set
    {
        //store the parameter set
        void* cardPtr;
        cardPtr = smmObj_genNodeGradeObj(name, SMMNODE_TYPE_FOODCHANCE, 0, energy, 0);
        if (smmdb_addTail(LISTNO_FOODCARD, cardPtr) != 0)
        {
            fclose(fp);
            return -1;
        }
        printf("=> %i. %s, energy %i\n", food_nr, name, energy);
        food_nr++;
    }
    fclose(fp);
    printf("Total number of food cards : %i\n", food_nr);



    //3. festival card config
    if ((fp = fopen(FESTFILEPATH,"r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", FESTFILEPATH);
        return -1;
    }

    printf("\n\nReading festival card component......\n");
    while (1 == fscanf(fp, "%s", name)) //read a festival card string
    {
        //store the parameter set
        void* cardPtr;
        cardPtr = smmObj_genNodeGradeObj(name, SMMNODE_TYPE_FESTIVAL, 0, 0, 0);
        if (smmdb_addTail(LISTNO_FESTCARD, cardPtr) != 0)
        {
            fclose(fp);
            return -1;
        }
        printf("=> %i. %s\n", festival_nr, name);
        festival_nr++;
    }
    fclose(fp);
    printf("Total number of festival cards : %i\n", festival_nr);

    //[추가] 설정 파일 내용 검사
    if (board_nr == 0 || food_nr == 0 || festival_nr == 0)
    {
        printf("[ERROR] config files must not be empty!\n");
        return -1;
    }


    //2. Player configuration ---------------------------------------------------------------------------------

    do
    {
        //input player number to player_nr
        printf("Input player no.:");
        scanf("%i", &player_nr);

        clearBuffer();      //[수정] fflush(stdin) -> clearBuffer()
    }
    while (player_nr <= 0 || player_nr > MAX_PLAYER);  //[수정] player -> player_nr
    generatePlayers(player_nr, smmObj_getNodeGradeEnergy(smmdb_getData(LISTNO_NODE, 0)));  //[수정] 초기 에너지 = 집(첫 노드) 보충 에너지


    //3. SM Marble game starts ---------------------------------------------------------------------------------
    while (isGraduated() == 0) //is anybody graduated?     [수정] while (1) -> isGraduated()
    {
        int die_result;

        //4-1. initial printing
        printPlayerStatus();
        printf("\n[ %s's turn ]\n", smm_player[turn].name);

        //4-2. die rolling (if not in experiment)
        if (smm_player[turn].isExperiment == 1)
        {
            doExperiment(turn);
        }
        else
        {
            die_result = rolldie(turn);     //[수정] 인자 누락
            printf("die result : %i\n", die_result);

            //4-3. go forward
            goForward(turn, die_result);    //[수정] 인자 누락

            //4-4. take action at the destination node of the board
            if (smm_player[turn].isGraduate == 0)
                actionNode(turn);           //[수정] 인자 누락
        }

        //4-5. next turn
        turn = (turn + 1) % player_nr;
    }

    //[추가] 게임 종료 : 졸업한 플레이어의 수강 강의 이름, 학점, 성적 출력
    for (i=0;i<player_nr;i++)
    {
        if (smm_player[i].isGraduate == 1)
        {
            printf("\n*************************************\n");
            printf(" Congratulations! %s graduated!\n", smm_player[i].name);
            printf("*************************************\n");
            printGrades(i);
        }
    }

    return 0;
}