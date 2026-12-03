//
//  smm_object.h
//  SMMarble object
//
//  Created by Juyeop Kim on 2023/11/05.
//

#ifndef smm_object_h
#define smm_object_h

/* node type :
    lecture,
    restaurant,
    laboratory,
    home,
    experiment,
    foodChance,
    festival
*/


/* grade :
    A+,
    A0,
    A-,
    B+,
    B0,
    B-,
    C+,
    C0,
    C-
*/

//[수정] smm_object.c 에만 있던 매크로를 헤더로 이동 (main.c 의 switch-case 에서 써야 하므로)
#define MAX_NODETYPE    7
#define MAX_GRADE       9

#define SMMNODE_TYPE_LECTURE      0
#define SMMNODE_TYPE_RESTAURANT   1
#define SMMNODE_TYPE_LABORATORY   2
#define SMMNODE_TYPE_HOME         3
#define SMMNODE_TYPE_GOTOLAB      4
#define SMMNODE_TYPE_FOODCHANCE   5
#define SMMNODE_TYPE_FESTIVAL     6

#define SMMNODE_GRADE_APLUS       0
#define SMMNODE_GRADE_AZERO       1
#define SMMNODE_GRADE_AMINU       2
#define SMMNODE_GRADE_BPLUS       3
#define SMMNODE_GRADE_BZERO       4
#define SMMNODE_GRADE_BMINU       5
#define SMMNODE_GRADE_CPLUS       6
#define SMMNODE_GRADE_CZERO       7
#define SMMNODE_GRADE_CMINU       8



//object generation
//[수정] smm_object.c 에 실제로 구현된 함수(void* 반환)와 선언을 일치시킴
void* smmObj_genNodeGradeObj(char* name, int type, int credit, int energy, int grade);


//member retrieving
//[수정] index 기반 getBoardXXX(int idx) -> 객체 포인터 기반 getNodeGradeXXX(void* ptr)
char* smmObj_getNodeGradeName(void *ptr);
int smmObj_getNodeGradeType(void *ptr);
int smmObj_getNodeGradeCredit(void *ptr);
int smmObj_getNodeGradeEnergy(void *ptr);
int smmObj_getNodeGradeGrade(void *ptr);      //[추가] 성적 꺼내기


//element to string
char* smmObj_getNodeName(int type);
char* smmObj_getGradeName(int grade);



//element to string



#endif /* smm_object_h */
//