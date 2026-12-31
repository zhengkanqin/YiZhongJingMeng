#include "DreamExam.h"

namespace DreamExam
{
namespace
{
    struct FEntry
    {
        const TCHAR *Prompt,*Answer,*Alt1,*Alt2,*Alt3,*Why;
    };
    struct FSection {const TCHAR* Name; const FEntry* Data; int Size;};
    // 语文
    constexpr FEntry Set0[]={
        {TEXT("“晚风把操场的喧闹悄悄收进书包。”主要用了哪种修辞？"),TEXT("拟人"),TEXT("反问"),TEXT("排比"),TEXT("对偶"),TEXT("赋予晚风整理书包的动作，写出了放学后校园渐渐安静的过程。")},
        {TEXT("下列句子中，哪一句没有语病？"),TEXT("校刊刊登了同学们的随笔。"),TEXT("通过参加读书会，使我开阔了眼界。"),TEXT("这次失误的原因是分工不当造成的。"),TEXT("同学们讨论并听取了报告。"),TEXT("其余三句分别有主语缺失、句式杂糅和语序颠倒的问题。")},
        {TEXT("“温故而知新”中，“故”的意思是"),TEXT("学过的知识"),TEXT("故乡"),TEXT("原因"),TEXT("特意"),TEXT("“故”和“新”相对，指过去学过的内容。")},
        {TEXT("“夜里，连墙上秒针走动的声音也听得清。”这句话怎样表现夜静？"),TEXT("以动衬静"),TEXT("借古讽今"),TEXT("欲扬先抑"),TEXT("托物言志"),TEXT("微小的声响也能听清，反衬出四周十分安静。")},
        {TEXT("图书馆给读者的提示中，用语最得体的是"),TEXT("请轻声交谈，给他人留一片安静。"),TEXT("谁都不许发出一点声音！"),TEXT("再吵就别看书了。"),TEXT("你们都给我安静些！"),TEXT("公共场所的提示要明确、简洁，也应照顾读者的感受。")},
        {TEXT("“花坛里有月季、茉莉、栀子。”句中的顿号表示"),TEXT("并列词语间的停顿"),TEXT("说话的中断"),TEXT("内容的省略"),TEXT("语气的转折"),TEXT("三种花的名称处于同一层次，用顿号分隔。")},
        {TEXT("“教室像一只靠岸的船。”本句的喻体是"),TEXT("靠岸的船"),TEXT("教室"),TEXT("像"),TEXT("一只"),TEXT("喻体是用来作比的事物。这里用船来比喻教室。")},
        {TEXT("“他先在门口停了停，又抬手轻轻敲门。”主要运用了"),TEXT("动作描写"),TEXT("心理描写"),TEXT("语言描写"),TEXT("外貌描写"),TEXT("“停”“抬手”“敲门”写的是人物做出的动作。")},
    };
    // 英语
    constexpr FEntry Set1[]={
        {TEXT("When I reached the gate yesterday, the bus _____ already left."),TEXT("had"),TEXT("has"),TEXT("will have"),TEXT("is"),TEXT("车开走发生在昨天到达校门之前，用过去完成时 had left。")},
        {TEXT("There _____ two notebooks and a pen on the desk."),TEXT("are"),TEXT("is"),TEXT("has"),TEXT("was"),TEXT("There be 句型中，靠近动词的 two notebooks 是复数。")},
        {TEXT("If it _____ tomorrow, we will practise in the gym."),TEXT("rains"),TEXT("rained"),TEXT("will rain"),TEXT("raining"),TEXT("表示将来的真实条件时，if 从句用一般现在时。")},
        {TEXT("The girl _____ won the race is in our class."),TEXT("who"),TEXT("which"),TEXT("where"),TEXT("whose"),TEXT("先行词为人，关系词在从句中作主语，选 who。")},
        {TEXT("My sister enjoys _____ photos of the lake after school."),TEXT("taking"),TEXT("take"),TEXT("to taking"),TEXT("took"),TEXT("enjoy 后接动名词，take 的动名词是 taking。")},
        {TEXT("We have studied here _____ we moved to this town."),TEXT("since"),TEXT("for"),TEXT("during"),TEXT("at"),TEXT("现在完成时中，since 引出开始的时间点，for 引出一段时长。")},
        {TEXT("To avoid waking the baby, she closed the door _____."),TEXT("softly"),TEXT("soften"),TEXT("softness"),TEXT("softer than"),TEXT("修饰 closed 的是副词，softly 意为轻轻地。")},
        {TEXT("This is the first time I _____ the school library."),TEXT("have visited"),TEXT("am visited"),TEXT("will visit"),TEXT("visiting"),TEXT("This is the first time 后通常使用现在完成时。")},
    };
    // 化学
    constexpr FEntry Set2[]={
        {TEXT("下列变化中，属于物理变化的是"),TEXT("冰融化成水"),TEXT("木炭燃烧"),TEXT("铁生锈"),TEXT("牛奶变酸"),TEXT("冰融化只改变水的状态，没有生成新物质。")},
        {TEXT("下列粒子中，带负电荷的是"),TEXT("电子"),TEXT("质子"),TEXT("中子"),TEXT("氢原子"),TEXT("电子带负电，质子带正电，中子和完整的氢原子不带净电荷。")},
        {TEXT("在化学反应前后，一定保持不变的是"),TEXT("原子的种类和总数"),TEXT("分子的总数"),TEXT("气体的体积"),TEXT("物质的种类"),TEXT("化学反应中原子重新组合，分子的种类或数目可能改变。")},
        {TEXT("下列物质中，属于单质的是"),TEXT("氧气"),TEXT("纯水"),TEXT("氯化钠"),TEXT("二氧化碳"),TEXT("单质是由同一种元素组成的纯净物。氧气仅含氧元素。")},
        {TEXT("同一元素的两种同位素一定具有相同的"),TEXT("质子数"),TEXT("中子数"),TEXT("质量数"),TEXT("原子质量"),TEXT("质子数决定元素种类，同位素的中子数不同。")},
        {TEXT("水分子中，氢原子数与氧原子数之比为"),TEXT("2 比 1"),TEXT("1 比 2"),TEXT("1 比 8"),TEXT("8 比 1"),TEXT("一个水分子含两个氢原子和一个氧原子。注意区分个数比与质量比。")},
    };
    // 生物
    constexpr FEntry Set3[]={
        {TEXT("植物细胞中，进行光合作用的主要场所是"),TEXT("叶绿体"),TEXT("核糖体"),TEXT("细胞壁"),TEXT("液泡"),TEXT("叶绿体中有吸收光能的色素和参与光合作用的酶。")},
        {TEXT("下列结构中，直接参与蛋白质合成的是"),TEXT("核糖体"),TEXT("细胞壁"),TEXT("液泡"),TEXT("中心体"),TEXT("核糖体是将氨基酸连接成多肽链的场所。")},
        {TEXT("与典型的动物细胞相比，成熟的叶肉细胞特有的结构是"),TEXT("细胞壁"),TEXT("细胞膜"),TEXT("细胞质"),TEXT("线粒体"),TEXT("植物细胞的细胞膜外还有细胞壁，动物细胞没有细胞壁。")},
        {TEXT("食物链“草 → 兔 → 鹰”中，生产者是"),TEXT("草"),TEXT("兔"),TEXT("鹰"),TEXT("兔和鹰"),TEXT("草通过光合作用制造有机物，是生产者。")},
        {TEXT("细胞生命活动的直接能源物质通常是"),TEXT("ATP"),TEXT("淀粉"),TEXT("纤维素"),TEXT("DNA"),TEXT("ATP 可直接为许多细胞生命活动提供能量。")},
        {TEXT("生态系统中，把有机物分解成无机物的主要角色是"),TEXT("分解者"),TEXT("初级消费者"),TEXT("次级消费者"),TEXT("顶级消费者"),TEXT("分解者将有机物中的元素归还无机环境，促进物质循环。")},
    };
    // 历史
    constexpr FEntry Set4[]={
        {TEXT("研究一所中学创办时的招生情况，最直接的原始资料是"),TEXT("当年的招生登记册"),TEXT("百年后创作的小说"),TEXT("新校区的导览图"),TEXT("近期的招生广告"),TEXT("当年形成的登记册直接记录了招生事实，仍应结合其他史料核对。")},
        {TEXT("两份回忆录对同一件事的记述不同，合理的做法是"),TEXT("核对作者经历并寻找其他史料"),TEXT("只采用字数较多的一份"),TEXT("只看装帧较新的一份"),TEXT("直接认定两份都不可信"),TEXT("考察来源和写作背景，并用独立史料相互印证。")},
        {TEXT("将公元前 221 年放在世纪年表上，应归入"),TEXT("公元前 3 世纪"),TEXT("公元前 2 世纪"),TEXT("公元 3 世纪"),TEXT("公元前 4 世纪"),TEXT("公元前 300 年至公元前 201 年属于公元前 3 世纪。")},
        {TEXT("下面四个朝代中，最早建立的是"),TEXT("秦朝"),TEXT("汉朝"),TEXT("唐朝"),TEXT("宋朝"),TEXT("按建立时间排列，依次是秦、汉、唐、宋。")},
        {TEXT("哪项材料最适合用来直接研究古代文字的形体？"),TEXT("出土的刻辞甲骨"),TEXT("现代历史剧台词"),TEXT("当代旅游海报"),TEXT("历史小说封面"),TEXT("甲骨上的刻辞保留了当时的文字形体。")},
        {TEXT("某校史展要按时间顺序陈列资料，应优先核实"),TEXT("各资料所记事件的年代"),TEXT("展板的颜色"),TEXT("照片的尺寸"),TEXT("说明文字的长短"),TEXT("编年排列的依据是事件发生的时间。")},
    };
    // 地理
    constexpr FEntry Set5[]={
        {TEXT("在等高距相同的同一幅等高线地形图上，坡度越陡的地方"),TEXT("等高线越密集"),TEXT("等高线越稀疏"),TEXT("海拔一定越低"),TEXT("海拔一定越高"),TEXT("相同高差对应的水平距离越短，坡度越陡。")},
        {TEXT("一幅比例尺为 1 比 50000 的地图上，2 厘米代表实地"),TEXT("1 千米"),TEXT("100 米"),TEXT("10 千米"),TEXT("25 千米"),TEXT("2 厘米乘以 50000 为 100000 厘米，即 1 千米。")},
        {TEXT("以下四条纬线中，周长最长的是"),TEXT("赤道"),TEXT("北回归线"),TEXT("南回归线"),TEXT("北极圈"),TEXT("纬线圈的周长从赤道向两极递减。")},
        {TEXT("地球上昼夜交替主要是由什么运动造成的？"),TEXT("地球自转"),TEXT("地球公转"),TEXT("月球公转"),TEXT("大陆漂移"),TEXT("地球自转使同一地点轮流进入白昼与黑夜。")},
        {TEXT("北半球夏至日，太阳直射点位于"),TEXT("北回归线"),TEXT("赤道"),TEXT("南回归线"),TEXT("北极圈"),TEXT("夏至日太阳直射点到达一年中最北的位置。")},
        {TEXT("在指向标向上的地图上，图中正东方位于"),TEXT("右方"),TEXT("左方"),TEXT("上方"),TEXT("下方"),TEXT("北方朝上时，南方朝下，西方在左，东方在右。")},
    };
    // 思想政治
    constexpr FEntry Set6[]={
        {TEXT("班级准备调整自习时间，最能体现民主协商的做法是"),TEXT("征求不同意见后共同讨论"),TEXT("班长私下决定"),TEXT("只听成绩最好的同学"),TEXT("不公布方案直接执行"),TEXT("协商需要各方表达意见，在沟通中寻求共识。")},
        {TEXT("两所学校的作息条件不同，制定方案时应当"),TEXT("具体问题具体分析"),TEXT("一律照搬同一方案"),TEXT("只看学校名称"),TEXT("忽略客观条件"),TEXT("把握不同事物的具体条件，才能选取适合的办法。")},
        {TEXT("校园调查中，哪种方法最能减少样本选择偏差？"),TEXT("按年级比例随机抽取学生"),TEXT("只访问自己的朋友"),TEXT("只询问同一社团"),TEXT("只看点赞最多的留言"),TEXT("分层随机抽样可以让不同年级得到更合理的代表。")},
        {TEXT("同学们把设想带到校园中试行，再据此修改方案。这体现了"),TEXT("实践是检验认识的重要途径"),TEXT("只靠想象就能得出结论"),TEXT("认识无需接受检验"),TEXT("既有方案永远适用"),TEXT("在实践中观察结果，可以检验并发展原有的认识。")},
        {TEXT("对待校园里的不同意见，哪项做法体现了理性讨论？"),TEXT("针对观点提供可以核实的证据"),TEXT("用人身攻击代替论证"),TEXT("忽视所有反例"),TEXT("把转发次数当成事实依据"),TEXT("理性讨论需要尊重发言者，也要审视观点的论据。")},
        {TEXT("一场校运会需要多个小组协作。最能体现整体观念的是"),TEXT("统筹各组工作并协调衔接"),TEXT("各组只考虑自己的方便"),TEXT("只安排开幕式"),TEXT("拒绝分享工作进度"),TEXT("把各部分有机结合，才能更好地发挥整体功能。")},
    };
    constexpr FSection Bank[]={
        {TEXT("语文"),Set0,UE_ARRAY_COUNT(Set0)},
        {TEXT("英语"),Set1,UE_ARRAY_COUNT(Set1)},
        {TEXT("化学"),Set2,UE_ARRAY_COUNT(Set2)},
        {TEXT("生物"),Set3,UE_ARRAY_COUNT(Set3)},
        {TEXT("历史"),Set4,UE_ARRAY_COUNT(Set4)},
        {TEXT("地理"),Set5,UE_ARRAY_COUNT(Set5)},
        {TEXT("思想政治"),Set6,UE_ARRAY_COUNT(Set6)},
    };
    constexpr int Maths=UE_ARRAY_COUNT(Bank), Physics=Maths+1, Subjects=Physics+1;

    // Store the correct option separately until all four texts have been written.
    FExamQuestion Compose(int Subject,int Number,int Level)
    {
        FExamQuestion Q;
        Q.Number=Number;
        Q.Level=Level;
        auto Assign=[&](FString Prompt,FString Answer,FString B,FString C,FString D,FString Why)
        {
            Q.Stem=MoveTemp(Prompt);
            Q.Options[0]=MoveTemp(Answer);
            Q.Options[1]=MoveTemp(B);
            Q.Options[2]=MoveTemp(C);
            Q.Options[3]=MoveTemp(D);
            Q.Explanation=MoveTemp(Why);
        };
        if(Subject<Maths)
        {
            const auto& Section=Bank[Subject];
            Q.Subject=Section.Name;
            Q.Number=1+(Number-1)%Section.Size;
            const auto& E=Section.Data[Q.Number-1];
            Assign(E.Prompt,E.Answer,E.Alt1,E.Alt2,E.Alt3,E.Why);
            return Q;
        }
        auto Values=[&](FString Prompt,int Result,const TCHAR* Unit,FString Why)
        {
            auto Answer=[Unit](int N){return FString::FromInt(N)+Unit;};
            const int Step=1+(Number/3)%4;
            Assign(MoveTemp(Prompt),Answer(Result),Answer(Result+Step),Answer(Result+2*Step),Answer(Result-1),MoveTemp(Why));
        };
        const int A=2+(Number*3+Level)%8, B=4+(Number*7+Level*3)%13;
        switch(Subject)
        {
        case Maths:
            Q.Subject=TEXT("数学");
            switch(Number%4)
            {
            case 0:
                Values(FString::Printf(TEXT("等差数列的首项为 %d，公差为 %d，求第 %d 项。"),B,A,Level+4),
                    B+(Level+3)*A,TEXT(""),FString::Printf(TEXT("从首项到第 %d 项，共增加 %d 个公差。因此结果为 %d + %d × %d。"),Level+4,Level+3,B,Level+3,A));
                break;
            case 1:
                Values(FString::Printf(TEXT("已知函数 f(x) = %dx + %d，求 f(%d) 的值。"),A,B,A+1),
                    A*(A+1)+B,TEXT(""),FString::Printf(TEXT("把 x 换成 %d，先乘后加，即 %d × %d + %d。"),A+1,A,A+1,B));
                break;
            case 2:
                Values(FString::Printf(TEXT("已知方程 %dx - %d = %d，求 x。"),A,B,A*(B+2)-B),B+2,TEXT(""),
                    FString::Printf(TEXT("等式两边同时加 %d，再同时除以 %d，可得 x = %d。"),B,A,B+2));
                break;
            default:
                Values(FString::Printf(TEXT("抛物线 y = (x - %d)^2 + %d 的最低点的纵坐标为"),A,B),B,TEXT(""),
                    FString::Printf(TEXT("平方项非负。当 x = %d 时平方项为零，函数取得最小值 %d。"),A,B));
            }
            break;
        case Physics:
            Q.Subject=TEXT("物理");
            switch(Number%4)
            {
            case 0:
                Values(FString::Printf(TEXT("一辆小车以 %d m/s 的速度做匀速直线运动，%d 秒内行驶多远？"),A,B),
                    A*B,TEXT(" m"),FString::Printf(TEXT("匀速直线运动的路程等于速度乘以时间，即 %d × %d 米。"),A,B));
                break;
            case 1:
                Values(FString::Printf(TEXT("质量为 %d kg 的物体以 %d m/s 的速率运动，其动能为"),A*2,B),
                    A*B*B,TEXT(" J"),FString::Printf(TEXT("动能等于质量与速度平方之积的一半，即 %d × %d × %d 焦耳。"),A,B,B));
                break;
            case 2:
                Values(FString::Printf(TEXT("质量为 %d kg 的物体受到 %d N 的合力，加速度大小为多少？"),B,A*B),
                    A,TEXT(" m/s^2"),FString::Printf(TEXT("根据牛顿第二定律，用合力 %d N 除以质量 %d kg，得到加速度的大小。"),A*B,B));
                break;
            default:
                Values(FString::Printf(TEXT("大小为 %d N 的恒力与位移同向。物体移动 %d m，该力做功多少？"),A,B),
                    A*B,TEXT(" J"),FString::Printf(TEXT("力和位移同向，功等于力的大小乘以位移的大小，即 %d × %d 焦耳。"),A,B));
            }
            break;
        }
        return Q;
    }
    void Shuffle(FExamQuestion& Q,FRandomStream& Rng,int Key)
    {
        for(int I=3;I>1;--I)Swap(Q.Options[I],Q.Options[Rng.RandRange(1,I)]);
        Q.Correct=Key;
        if(Key!=0)Swap(Q.Options[0],Q.Options[Key]);
    }
}

void Reorder(FExamQuestion& Question,int Index,FRandomStream& Rng)
{
    const int Correct=Question.Correct;
    if(Correct!=0)Swap(Question.Options[Correct],Question.Options[0]);
    const int NewIndex=Index==Count-1?2:(Correct+Rng.RandRange(1,3))%4;
    Shuffle(Question,Rng,NewIndex);
}
TArray<FExamQuestion> Draw(FRandomStream& Rng,const TArray<FExamQuestion>* Previous)
{
    static_assert(Count<=Subjects);
    int Pool[Subjects];
    for(int I=0;I<Subjects;++I)Pool[I]=I;
    TArray<FExamQuestion> Paper;
    Paper.Reserve(Count);
    for(int I=0;I<Count;++I)
    {
        Swap(Pool[I],Pool[Rng.RandRange(I,Subjects-1)]);
        const int Number=Rng.RandRange(1,1000);
        FExamQuestion Q=Compose(Pool[I],Number,Rng.RandRange(1,5));
        // A second paper at the same desk never repeats the previous stem.
        if(Previous&&Previous->ContainsByPredicate([&Q](const auto& A){return Q.Stem==A.Stem;}))
            Q=Compose(Pool[I],1+Number%1000,1+(Q.Level%5));
        Shuffle(Q,Rng,I==Count-1?2:Rng.RandRange(0,3));
        Paper.Add(MoveTemp(Q));
    }
    return Paper;
}

bool ValidateBank()
{
    FRandomStream Rng(1907);
    for(int S=0;S<Subjects;++S)
    for(int N=1;N<=(S<Maths?Bank[S].Size:1000);++N)
    for(int L=1;L<=(S<Maths?1:5);++L)
    {
        const auto Q=Compose(S,N,L);
        if(Q.Stem.IsEmpty()||Q.Explanation.IsEmpty())return false;
        for(int I=0;I<4;I++)
        {
            if(Q.Options[I].IsEmpty())return false;
            for(int J=0;J<I;J++)if(Q.Options[I]==Q.Options[J])return false;
            auto Shuffled=Q;
            Shuffle(Shuffled,Rng,I);
            if(Shuffled.Correct!=I||Shuffled.Options[I]!=Q.Options[0])return false;
            Reorder(Shuffled,N%Count,Rng);
            if(Shuffled.Options[Shuffled.Correct]!=Q.Options[0]||(N%Count==Count-1&&Shuffled.Correct!=2))return false;
        }
    }
    for(int Trial=0;Trial<256;Trial++)
    {
        auto Paper=Draw(Rng);
        TSet<FString> Unique;
        for(const auto& Q:Paper)Unique.Add(Q.Subject);
        if(Paper.Num()!=Count||Unique.Num()!=Count||Paper.Last().Correct!=2)return false;
        const auto FreshPaper=Draw(Rng,&Paper);
        for(const auto& Q:FreshPaper)
            if(Paper.ContainsByPredicate([&Q](const auto& A){return A.Stem==Q.Stem;}))return false;
    }
    return true;
}
}
