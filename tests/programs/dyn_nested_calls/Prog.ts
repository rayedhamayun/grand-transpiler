function inc(x: any): any {
    return x + 1;
}

function dbl(x: any): any {
    return x * 2;
}

function tag(x: any): any {
    return "v" + x;
}

export function run(): void {
    console.log(tag(dbl(inc(4))));
    console.log(inc(dbl(inc(dbl(1)))));
}
