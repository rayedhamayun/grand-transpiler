function label(value: any): string {
    return `[${value}]`;
}

export function run(): void {
    console.log(label(5));
    console.log(label("five"));
    let mixed: any = 1;
    console.log(`now ${mixed}`);
    mixed = "one";
    console.log(`now ${mixed}`);
}
