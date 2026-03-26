func add_double([double]x, [double]y) -> [double] {
    return x + y;
}

func multiply_double([double]x, [double]y) -> [double] {
    return x * y;
}

var: [double] r1 = add_double(3.5, 2.5);
var: [double] r2 = multiply_double(2.0, 3.5);
print r1;
print r2;
