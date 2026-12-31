// Typed subset of constant integral expressions used for layout and array
// extents. Keep parse and evaluation separate and reject undefined operations.
struct Extent65 {
 struct Node{char op;int left,right;int64_t value;};
 const std::vector<Token>& tokens;size_t pos;
 std::vector<Node> tree;
 explicit Extent65(const std::vector<Token>& input,size_t start):tokens(input),pos(start){}
 bool accept(char v){
    if(pos>=tokens.size()||tokens[pos].val.size()!=1||tokens[pos].val[0]!=v)return false;
    ++pos;return true;
 }
 int add(char op,int a,int b,int64_t value=0){
    if(tree.size()>=512)return -1;
    tree.push_back({op,a,b,value});return int(tree.size()-1);
 }
 static int precedence(char op){
    switch(op){
    case '|':return 1;case '^':return 2;case '&':return 3;
    case '+':case '-':return 4;
    case '*':case '/':case '%':return 5;
    default:return 0;
    }
 }
 int parse(int level=1,int depth=0){
    if(depth>64||pos>=tokens.size())return -1;
    int root=-1;
    if(accept('(')){
      root=parse(1,depth+1);if(!accept(')'))return -1;
    }else if(accept('-')||accept('+')||accept('~')){
      char op=tokens[pos-1].val[0];int v=parse(6,depth+1);
      if(v<0)return -1;
      root=add(op,v,-1);
    }else{
      auto start=pos;int64_t n=0;
      while(pos<tokens.size()&&tokens[pos].val.size()==1&&std::isdigit((unsigned char)tokens[pos].val[0])){
         if(pos>start&&(tokens[pos-1].b!=tokens[pos].a||tokens[start].val=="0"))return -1;
         n=n*10+tokens[pos++].val[0]-'0';
         if(n>INT32_MAX)return -1;
      }
      if(start==pos)return -1;
      root=add('n',-1,-1,n);
    }
    if(root<0)return -1;
    while(pos<tokens.size()&&tokens[pos].val.size()==1){
       char op=tokens[pos].val[0];int power=precedence(op);if(power<level)break;
       ++pos;
       if(pos<tokens.size()&&tokens[pos-1].b==tokens[pos].a&&tokens[pos].val==string(1,op))return -1;
       int rhs=parse(power+1,depth+1);
       if(rhs<0)return -1;
       root=add(op,root,rhs);if(root<0)return -1;
    }
    return root;
 }
 int evaluate(size_t& end){
    auto index=parse();if(index<0)return -1;
    for(auto& n:tree){
       if(n.op=='n')continue;
       int64_t a=tree[n.left].value,b=n.right<0?0:tree[n.right].value;
       if((n.op=='/'||n.op=='%')&&b==0)return -1;
       switch(n.op){
       case '~':n.value=~a;break;
       case '+':n.value=a+b;break;
       case '-':n.value=n.right<0?-a:a-b;break;
       case '*':n.value=a*b;break;
       case '/':n.value=a/b;break;
       case '%':if(a<0||b<0)return -1;n.value=a%b;break;
       case '&':n.value=a&b;break;
       case '|':n.value=a|b;break;
       case '^':n.value=a^b;break;
       default:return -1;
       }
       if(n.value<INT32_MIN||n.value>INT32_MAX)return -1;
    }
    end=pos;return int(tree[index].value);
 }
};
