func shadow_global() -> [int] {
    var: [int] x = 100;
    return x;
}

var: [int] x = 5;
var: [int] global = x;
var: [int] local = shadow_global();
print global;
print local;
