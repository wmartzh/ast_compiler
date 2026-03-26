func add([int]x, [int]y) -> [int] {
    return x + y;
}

func multiply([int]x, [int]y) -> [int] {
    return x * y;
}

func subtract([int]x, [int]y) -> [int] {
    return x - y;
}

var: [int] r1 = multiply(add(2, 3), 4);
var: [int] r2 = add(multiply(3, 4), 5);
var: [int] r3 = subtract(multiply(10, 2), add(5, 5));
print r1;
print r2;
print r3;
