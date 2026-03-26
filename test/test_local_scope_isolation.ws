func outer([int]a) -> [int] {
    var: [int] b = a + 5;
    return b;
}

func inner([int]x) -> [int] {
    var: [int] b = x * 10;
    return b;
}

var: [int] r1 = outer(10);
var: [int] r2 = inner(10);
print r1;
print r2;
