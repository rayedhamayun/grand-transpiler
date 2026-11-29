function twice(value: any): any {
    return value + value;
}

export function run(): void {
    console.log(twice(21));
    console.log(twice("ab"));
    let mixed: any = 4;
    mixed = twice(mixed);
    console.log(mixed);
    mixed = "x";
    mixed = twice(mixed);
    console.log(mixed);
}
