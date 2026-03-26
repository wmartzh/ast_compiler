func local_vars([int]x) -> [int] {
    var: [int] y = x * 2;
    var: [int] z = y + 10;
    return z;
}

var: [int] result = local_vars(5);
print result;
