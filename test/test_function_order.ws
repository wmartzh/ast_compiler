func second([int]x) -> [int] {
    return x + 10;
}

func first([int]x) -> [int] {
    return x * 2;
}

func third([int]x) -> [int] {
    return x - 5;
}

var: [int] r1 = first(5);
var: [int] r2 = second(10);
var: [int] r3 = third(20);
print r1;
print r2;
print r3;
