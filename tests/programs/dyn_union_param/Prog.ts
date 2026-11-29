function show(value: any): string {
    return "[" + value + "]";
}

export function run(): void {
    console.log(show(7));
    console.log(show("seven"));
    console.log(show(7) + show("7"));
}
