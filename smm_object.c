//
//  smm_node.c
//  SMMarble
//
//  Created by Juyeop Kim on 2023/11/05.
//

#include "smm_common.h"
#include "smm_object.h"
#include <string.h>

//[수정] MAX_NODETYPE, MAX_GRADE, SMMNODE_TYPE_xxx, SMMNODE_GRADE_xxx 매크로는 smm_object.h 로 이동

#define MAX_NODE        50


static char smmNodeName[MAX_NODETYPE][MAX_CHARNAME] = {
    "lecture",
    "restaurant",
    "laboratory",
    "home",
    "gotoLab",          //[수정] 오타 goroLab -> gotoLab
    "foodChance",
    "festival"
};

static char smmGradeName[MAX_GRADE][MAX_CHARNAME] = {
    "A+",
    "A0",
    "A-",
    "B+",
    "B0",
    "B-",
    "C+",
    "C0",
    "C-"
};


//노드, 음식카드, 축제카드, 수강 이력을 모두 이 구조체 하나로 표현
typedef struct {
     char name[MAX_CHARNAME];
     int type;
     int credit;
     int energy;
     int grade;
} smmObj_nodeGrade_t;


#if 0
smmObj_node_t smmObj_boardNode[MAX_NODE];
static int board_nr =0;
#endif

//object generation
//[수정] 함수 이름 smmObj_genObjectGradeObj -> smmObj_genNodeGradeObj (main.c 에서 부르는 이름과 통일)
void* smmObj_genNodeGradeObj(char* name, int type, int credit, int energy, int grade)
{
    smmObj_nodeGrade_t* ptr = malloc(sizeof(smmObj_nodeGrade_t));

    //[추가] 메모리 할당 실패 처리 (출력은 main.c 에서만 하므로 NULL 만 반환)
    if (ptr == NULL)
        return NULL;

    strcpy(&ptr->name[0], name);
    ptr->type = type;
    ptr->credit = credit;
    ptr->energy = energy;
    ptr->grade = grade;

    return ptr;
}

//member retrieving
char* smmObj_getNodeGradeName(void *ptr)
{
    smmObj_nodeGrade_t* oPtr = ptr;         //[수정] 오타 oPrt -> oPtr (아래 줄과 이름 불일치)
    return &oPtr->name[0];
}

int smmObj_getNodeGradeType(void *ptr)
{
    smmObj_nodeGrade_t* oPrt = ptr;
    return oPrt->type;
}

int smmObj_getNodeGradeCredit(void *ptr)
{
    smmObj_nodeGrade_t* oPrt = ptr;
    return oPrt->credit;
}

int smmObj_getNodeGradeEnergy(void *ptr)
{
    smmObj_nodeGrade_t* oPrt = (smmObj_nodeGrade_t*)ptr;
    return oPrt->energy;
}

//[추가] 수강 이력 객체의 성적 꺼내기
int smmObj_getNodeGradeGrade(void *ptr)
{
    smmObj_nodeGrade_t* oPrt = (smmObj_nodeGrade_t*)ptr;
    return oPrt->grade;
}



//element to string
char* smmObj_getNodeName(int type)
{
    return smmNodeName[type];
}

char* smmObj_getGradeName(int grade)
{
    return smmGradeName[grade];
}