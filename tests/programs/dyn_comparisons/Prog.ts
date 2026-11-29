function show(label: string, value: boolean): void {
    console.log(label + (value ? " yes" : " no"));
}

export function run(): void {
    const a: any = 3;
    const b: any = 8;
    show("lt", a < b);
    show("le", a <= 3);
    show("gt", a > b);
    show("ge", b >= 8);
    show("eq", a == 3);
    show("ne", a != b);
}
