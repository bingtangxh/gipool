#include "gipool.h"

static const char* month_table[]={
    "Jan", "Feb", "Mar", "Apr", "May", "Jun",
    "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"
};

unsigned short shortmonth_to_number(const char* mon);
_Bool isPoolInOrder(int i);
int findLongest(const CharMapType TargetCharMap[]);
int findLongestEnglish(const CharMapType TargetCharMap[]);
void getDaysPassedSinceLastUp(void);
time_t makeTimeFromYMDHMS(uint16_t y,uint8_t m,uint8_t d,int hour,int min,int sec);
int daysSinceSinglePoolEnds(const WishPoolType pool);
void swap(int* a,int* b);
int partition(int days[],int indices[],int low,int high);
void quickSort(int days[],int indices[],int low,int high);
void arrangeByDaysPassedSinceLastUp(void);
int poolEndHour(uint8_t half);
int poolStartHour(uint8_t half);
PoolLinkList createPoolNode(const WishPoolType WishPool1);

unsigned short shortmonth_to_number(const char* mon)
{
    for(unsigned short i=0; i<12; i++) {
        if(strcmp(mon,month_table[i])==0) {
            return i+1;
        }
    }
    return 0;
}

_Bool convertCompileTime(char* date)
{
    int gotten=0;
    char month_str[4];
    unsigned short month=0;
    unsigned short day=0;
    unsigned int year=0;

    if((gotten=
#ifdef _MSC_VER
        sscanf_s(__DATE__,"%3s %hu %u",month_str,4U,&day,&year)
#else
        sscanf(__DATE__,"%3s %hu %u",month_str,&day,&year)
#endif
        )==3&&
        (month=shortmonth_to_number(month_str))!=0) {
#ifdef _MSC_VER
        _snprintf_s(date,DATE_LENGTH,DATE_LENGTH-1,"%u-%hu-%hu",year,month,day);
#else
        snprintf(date,DATE_LENGTH,"%u-%hu-%hu",year,month,day);
#endif
        return 0;
    }

#ifdef _MSC_VER
    strcpy_s(date,DATE_LENGTH,__DATE__);
#else
    strcpy(date,__DATE__);
#endif
    return 1;
}

_Bool isPoolInOrder(int i)
{
    _Bool result=0;
    time_t a=makeTimeFromYMDHMS(CuWishPool[i].startY,CuWishPool[i].startM,CuWishPool[i].startD,poolStartHour(CuWishPool[i].half),0,0);
    time_t b=makeTimeFromYMDHMS(CuWishPool[i].endY,CuWishPool[i].endM,CuWishPool[i].endD,poolEndHour(CuWishPool[i].half),0,0);
    // 该函数要求 ( 0<=i && i+1<(int)poolCount )
    // 20 用于标识这是前瞻公布的混池，尚不明确具体是上半还是下半
    // 所以检测顺序的时候排除 half 是 20 的卡池或者下一个卡池的 half 是 20 的卡池
    if(CuWishPool[i].half==MIXED_POOL_PREVIEW||CuWishPool[i+1].half==MIXED_POOL_PREVIEW) return 0;
    if(
        (CuWishPool[i].major>CuWishPool[i+1].major) // 上一卡池大版本大于下一卡池大版本
        ||
        ((CuWishPool[i].major==CuWishPool[i+1].major)&&(CuWishPool[i].minor>CuWishPool[i+1].minor)) // 上一卡池大版本等于下一卡池大版本且上一卡池小版本大于下一卡池小版本
        ||
        ((CuWishPool[i].major<CuWishPool[i+1].major)&&(CuWishPool[i+1].minor>0)) // 上一卡池大版本小于下一卡池大版本没问题，但是下一卡池小版本大于 0
        )
    {
        printf("Wrong pool sequence: %d.%d.%d version greater than %d.%d.%d\n",
            CuWishPool[i].major,CuWishPool[i].minor,CuWishPool[i].half,
            CuWishPool[i+1].major,CuWishPool[i+1].minor,CuWishPool[i+1].half);
        result=1;       
    }
    if(
        !
        (
        (CuWishPool[i].major<CuWishPool[i+1].major) 
        ||
        ((CuWishPool[i].major==CuWishPool[i+1].major)&&(CuWishPool[i].minor<CuWishPool[i+1].minor))
        )
        &&
        ((CuWishPool[i].half%10)>(CuWishPool[i+1].half%10))
    ) // 版本相同（版本大于的情况在上面已被“或”为真），这里则要求不小于才为真，所以只能相同，然后相同时“半”分前者大于后者
        
    {
        printf("Wrong pool sequence: %d.%d.%d half greater than %d.%d.%d\n",
            CuWishPool[i].major,CuWishPool[i].minor,CuWishPool[i].half,
            CuWishPool[i+1].major,CuWishPool[i+1].minor,CuWishPool[i+1].half);
        result=1;
    }
    if(
        makeTimeFromYMDHMS(CuWishPool[i].startY,CuWishPool[i].startM,CuWishPool[i].startD,poolStartHour(CuWishPool[i].half),0,0)>=
        makeTimeFromYMDHMS(CuWishPool[i].endY,CuWishPool[i].endM,CuWishPool[i].endD,      poolEndHour(CuWishPool[i].half),0,0)
    ) //  卡池的开始时间大于等于结束时间
        
    {
        printf("Wrong pool sequence: %d.%d.%d start time greater than or equal to its end time\n",
            CuWishPool[i].major,CuWishPool[i].minor,CuWishPool[i].half);
        result=1;
    }


    if(
        (
            makeTimeFromYMDHMS(CuWishPool[i].endY,CuWishPool[i].endM,CuWishPool[i].endD,poolEndHour(CuWishPool[i].half),0,0)>
            makeTimeFromYMDHMS(CuWishPool[i+1].startY,CuWishPool[i+1].startM,CuWishPool[i+1].startD,poolStartHour(CuWishPool[i+1].half),0,0)
        )
        &&
        (
            (CuWishPool[i].half%10)<(CuWishPool[i+1].half%10)
        )
    ) // 上一卡池的结束时间大于下一卡池的开始时间并且上一卡池的半版本小于下一卡池的半版本
    
    {
        printf("Wrong pool sequence: %d.%d.%d end time greater than %d.%d.%d start time\n",
            CuWishPool[i].major,CuWishPool[i].minor,CuWishPool[i].half,
            CuWishPool[i+1].major,CuWishPool[i+1].minor,CuWishPool[i+1].half);
        result=1;
    }
    return result;
}

void initDynamicThings(void)
{
    size_t i=0;
    CuCharMap=CharMap;
    CuWishPool=WishPool;
    CuCynoJokes=CynoJokes;
    getCharandPoolCount();
    getCynoJokesCount();
    if(useOnlineUpdating()) {
        // 这三行也可能会是由 useOnlineUpdating() 函数内部的逻辑来执行，这里 initDynamicThings() 函数只是为了保险起见
        CuCharMap=onlineUpdatedCharMap;
        CuWishPool=onlineUpdatedWishPool;
        CuCynoJokes=onlineUpdatedCynoJokes;
    }


    longestChineseIndex=(size_t)findLongest(CuCharMap);
    longestChineseNameLength=wcslen(CuCharMap[longestChineseIndex].name_cn);
    longestEnglishIndex=(size_t)findLongestEnglish(CuCharMap);
    longestEnglishNameLength=strlen(CuCharMap[longestEnglishIndex].name);

    getDaysPassedSinceLastUp();

    arrangedInOrderOfDays=(int*)tMalloc(charCount*sizeof(int));
    EXIT_IF_NULL(arrangedInOrderOfDays,-1);

    for(i=0; i<charCount; i++) {
        arrangedInOrderOfDays[i]=(int)i;
    }
    arrangeByDaysPassedSinceLastUp();

    PoolLinkLists=(PoolLinkList*)tMalloc(sizeof(PoolLinkList)*charCount);
    EXIT_IF_NULL(PoolLinkLists,-1);
    memset(PoolLinkLists,0,sizeof(PoolLinkList)*charCount);

    localizedNames=(char**)tMalloc(charCount*sizeof(char*));
    EXIT_IF_NULL(localizedNames,-1);
    memset(localizedNames,0,charCount*sizeof(char*));
    for(i=0; i<charCount; i++) {
        localizedNames[i]=localize(CuCharMap[i].name_cn);
        EXIT_IF_NULL(localizedNames[i],index2Id(i));
    }
}

size_t getSplitResultExpectedLength(void)
{
    size_t result=0;
    result+=3+3; // 3 digits for ID, 3 for " | "
    result+=(int)localizedMemLen(CuCharMap[longestChineseIndex].name_cn);
    result+=3; // 3 for " | "
    result+=(int)longestEnglishNameLength;
    result+=1; // 1 for "\n"
    result*=charCount;
    return result;
}

int checkIntegrity(void)
{
    // 该函数用到了 charCount 和 poolCount 这两个全局变量
    // 所以在调用该函数之前必须先调用 getCharandPoolCount() 或者 initDynamicThings() 函数来初始化这两个变量
    // 不过该函数也只会在 main 函数中被调用了
    int errorlevel=0,i=0;
    unsigned int i1=0;
    size_t excludedPoolIndex=0;

    for(i1=0; i1<charCount; i1++) {
        if(CuCharMap[i1].attrib==ROLE_TYPE_EXCLUDED) {
            excludedPoolIndex++;
            continue;
        }
        if(CuCharMap[i1].id!=(int)(i1-excludedPoolIndex)) {
            printf("Error: Character ID mismatch: %d != %d\n",CuCharMap[i1].id,(int)(i1-excludedPoolIndex));
            excludedPoolIndex++;
            continue;
        }
    }

    for(i=0; i+1<(int)poolCount; i++) {
        isPoolInOrder(i);
        // 这里提示的卡池编号是从 1 开始数的
    }

    return errorlevel;
}

int findLongest(const CharMapType TargetCharMap[])
{
    size_t currentLen=0,maxLen=0,i=0;
    int maxIndex=-1;

    for(i=0; i<charCount; i++) {
        currentLen=wcslen(TargetCharMap[i].name_cn);
        if(currentLen>maxLen) {
            maxIndex=(int)i;
            maxLen=currentLen;
        }
    }
    return maxIndex;
}

int findLongestEnglish(const CharMapType TargetCharMap[])
{
    size_t currentLen=0,maxLen=0,i=0;
    int maxIndex=-1;

    for(i=0; i<charCount; i++) {
        currentLen=strlen(TargetCharMap[i].name);
        if(currentLen>maxLen) {
            maxIndex=(int)i;
            maxLen=currentLen;
        }
    }
    return maxIndex;
}

void getDaysPassedSinceLastUp(void)
{
    size_t c=0,p=0,i=0;
    if(daysPassedSinceLastUP!=NULL) {
        tFree(daysPassedSinceLastUP);
    }

    daysPassedSinceLastUP=(int*)tMalloc(sizeof(int)*charCount);
    EXIT_IF_NULL(daysPassedSinceLastUP,-1);

    for(c=0; c<charCount; c++) {
        int lastPoolIndex=-1;

        if(poolCount<=0) {
            daysPassedSinceLastUP[c]=INT_MIN;
            continue;
        }

        for(p=poolCount-1; p+1!=0; p--) {
            // 等同于循环条件写 (p--)>0,循环后操作不写，但我不喜欢写(p--)>0这样的

            if(CuCharMap[c].attrib==5) {
                for(i=0; i<MAX_POOL_UP5_COUNT&&CuWishPool[p].up5[i]!=0; i++) {
                    if(CuWishPool[p].up5[i]==index2Id(c)) {
                        lastPoolIndex=(int)p;
                        goto FOUND;
                    }
                }
            }
            else if(CuCharMap[c].attrib==4) {
                for(i=0; i<MAX_POOL_UP4_COUNT&&CuWishPool[p].up4[i]!=0; i++) {
                    if(CuWishPool[p].up4[i]==index2Id(c)) {
                        lastPoolIndex=(int)p;
                        goto FOUND;
                    }
                }
            }
            else {
                lastPoolIndex=-1;
                goto FOUND;
            }
        }
    FOUND:
        if(lastPoolIndex>=0) {
            daysPassedSinceLastUP[c]=daysSinceSinglePoolEnds(CuWishPool[lastPoolIndex]);
        }
        else {
            daysPassedSinceLastUP[c]=INT_MIN;
        }
    }
}

time_t makeTimeFromYMDHMS(uint16_t y,uint8_t m,uint8_t d,int hour,int min,int sec)
{
    struct tm t={ 0 };
    t.tm_year=y-1900;
    t.tm_mon=m-1;
    t.tm_mday=d;
    t.tm_hour=hour;
    t.tm_min=min;
    t.tm_sec=sec;
    t.tm_isdst=-1;
    return mktime(&t);
}

int daysSinceSinglePoolEnds(const WishPoolType pool)
{
    // 待修复：仅在用户电脑时区为 GMT+8 时，此处获得天数才是正确的
    time_t now=time(NULL);
    int hour=poolEndHour(pool.half);
    time_t end;
    double diff;

    if(hour==INT_MIN) {
        return INT_MIN;
    }

    end=makeTimeFromYMDHMS(pool.endY,pool.endM,pool.endD,hour,0,0);
    diff=difftime(now,end)/(24*60*60);

    if(diff<0) {
        return ((int)diff)-1;
    }
    if(diff>0) {
        return ((int)diff)+1;
    }
    return 0;
}

void swap(int* a,int* b)
{
    int temp=0;
    if(a==b||*a==*b) {
        return;
    }
    temp=*a;
    *a=*b;
    *b=temp;
}

int partition(int days[],int indices[],int low,int high)
{
    int pivot=days[indices[high]];
    int i=low-1,j=0;

    for(j=low; j<=high-1; j++) {
        if(days[indices[j]]>pivot) {
            i++;
            swap(&indices[i],&indices[j]);
        }
    }

    swap(&indices[i+1],&indices[high]);
    return i+1;
}

void quickSort(int days[],int indices[],int low,int high)
{
    int pi=0;
    if(low<high) {
        pi=partition(days,indices,low,high);
        quickSort(days,indices,low,pi-1);
        quickSort(days,indices,pi+1,high);
    }
}

void arrangeByDaysPassedSinceLastUp(void)
{
    if(charCount>0) {
        quickSort(daysPassedSinceLastUP,arrangedInOrderOfDays,0,(int)charCount-1);
    }
}

void freeDynamicThings(void)
{
    PoolLinkList currentNode=NULL;
    PoolLinkList currentNext=NULL;
    size_t i=0;

    tFree(daysPassedSinceLastUP);
    daysPassedSinceLastUP=NULL;

    tFree(arrangedInOrderOfDays);
    arrangedInOrderOfDays=NULL;

    if(PoolLinkLists!=NULL) {
        for(i=0; i<charCount; i++) {
            currentNode=PoolLinkLists[i];
            while(currentNode!=NULL) {
                currentNext=currentNode->next;
                tFree(currentNode);
                currentNode=currentNext;
            }
        }
        tFree(PoolLinkLists);
        PoolLinkLists=NULL;
    }

    tFree(splitResult);
    splitResult=NULL;

    if(localizedNames!=NULL) {
        for(i=0; i<charCount; i++) {
            if(localizedNames[i]!=NULL) {
                tFree(localizedNames[i]);
                localizedNames[i]=NULL;
            }
        }
        tFree(localizedNames);
        localizedNames=NULL;
    }
}

int poolEndHour(uint8_t half)
{
    switch(half%10) {
    case 1:
        return 18;
    case 2:
        return 15;
    case 3:
        return 15;
    default:
        return INT_MIN;
    }
}

int poolStartHour(uint8_t half)
{
    switch(half%10) {
    case 1:
        return 11;
    case 2:
        return 18;
    case 3:
        return 18;
    default:
        return INT_MIN;
    }
}

_Bool buildPoolLinkList(size_t index,const WishPoolType WishPools[])
{
    PoolLinkList current=NULL;
    PoolLinkList currentNext=NULL;
    size_t fiveCount=ARRAY_SIZE(WishPools[0].up5);
    size_t fourCount=ARRAY_SIZE(WishPools[0].up4);
    size_t i=0,j=0;
    int id=0;

    if(index>=charCount)
    {
        puts("Error: index is greater than charCount. buildPoolLinkList failed.");
        return 1;
    }
    RETURN_IF_NULL(WishPools,1);
    RETURN_IF_NULL(PoolLinkLists,1);
    // 如果链表不是空，那就先先清空，从头重建
    if(PoolLinkLists[index]!=NULL) {
        current=PoolLinkLists[index];
        while(current!=NULL) {
            currentNext=current->next;
            tFree(current);
            current=currentNext;
        }
        PoolLinkLists[index]=NULL;
    }

    id=index2Id(index);

    if(CuCharMap[index].attrib!=5&&CuCharMap[index].attrib!=4&&(CuCharMap[index].attrib&3)!=3) {
        // 来到这里说明查询的角色类型不是会UP的
        // 注意刻晴是特殊的开服常驻但是海灯节被拉出来UP了一次，因为过年不能让看殡仪馆的胡桃UP
        return 1;
    }
    else
    {
        for(i=0; i<poolCount; i++) {
            for(
                j=0;
                CuCharMap[index].attrib==4 ?
                j<fourCount&&WishPools[i].up4[j]!=0 :
                j<fiveCount&&WishPools[i].up5[j]!=0;
                j++
                ) {
                if(
                    CuCharMap[index].attrib==4 ?
                    WishPools[i].up4[j]==id :
                    WishPools[i].up5[j]==id
                    ) {

                    currentNext=createPoolNode(WishPools[i]);
                    if(currentNext==NULL) {
                        puts("Failed to allocate memory for a new pool node while building pool link list.\r");
                        return 1;
                    }

                    if(PoolLinkLists[index]==NULL) {
                        PoolLinkLists[index]=current=currentNext;
                    }
                    else if(current!=NULL) {
                        current->next=currentNext;
                        current=current->next;
                    }
                    else {
                        puts(
                            CuCharMap[index].attrib==5 ?
                            "Error: 'current' is NULL while building pool link list for 5-star character.\r\nPlease report this bug to the developer.\r" :
                            "Error: 'current' is NULL while building pool link list for 4-star character.\r\nPlease report this bug to the developer.\r"
                        );
                        tFree(currentNext);
                        return 1;
                    }
                }
            }
        }
        return 0;
    }
    // 不应该来到这里的才对，这个死代码会导致 C4702 警告
    // return 1;
}

PoolLinkList createPoolNode(const WishPoolType WishPool1)
{
    PoolLinkList target=(PoolLinkList)tMalloc(sizeof(PoolNodeType));
    RETURN_IF_NULL(target,NULL);
    target->major=WishPool1.major;
    target->minor=WishPool1.minor;
    target->half=WishPool1.half;
    target->next=NULL;
    return target;
}

void help(void)
{
    puts("Genshin Impact Wish Pool Information Tool\r");
    puts("\r");
    puts("Copyright (c) 2025-2026 BingtangXH.\r");
    puts("May the Anemo God bless you.\r");
    puts("\r");
}
