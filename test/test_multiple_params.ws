func sum_three([int]a, [int]b, [int]c) -> [int] {
    return a + b + c;
}

func sum_four([int]w, [int]x, [int]y, [int]z) -> [int] {
    return w + x + y + z;
}

var: [int] r1 = sum_three(10, 20, 30);
var: [int] r2 = sum_four(5, 10, 15, 20);
print r1;
print r2;
