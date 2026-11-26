function show(value: any): string {
    return "[" + value + "]";
}

function bump(value: any): any {
    return value + 1;
}

export function run(): void {
    let item: any = 41;
    console.log(show(item));
    item = bump(item);
    console.log(item);
    item = "forty";
    console.log(show(item));
    item = bump(item);
    console.log(item);
    if (item === "forty1") {
        console.log("text now");
    }

    let flag: any = 0;
    if (flag) {
        console.log("never");
    }
    flag = "set";
    if (flag) {
        console.log("truthy " + flag);
    }
}
