func add([int]x, [int]y) -> [int] {
    return x + y;
}

func multiply([int]x, [int]y) -> [int] {
    return x * y;
}

func divide([int]x, [int]y) -> [int] {
    return x / y;
}

var: [int] r1 = add(multiply(2, 3), divide(10, 2));
var: [int] r2 = multiply(add(5, 5), add(2, 3));
print r1;
print r2;
