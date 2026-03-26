func add_mixed([int]x, [double]y) -> [double] {
    return x + y;
}

var: [int] i = 5;
var: [double] d = 2.5;
var: [double] result = add_mixed(i, d);
print result;
