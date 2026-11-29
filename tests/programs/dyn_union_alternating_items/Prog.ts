function item(i: number): any {
    return i % 2 === 0 ? i * i : "x" + i;
}

export function run(): void {
    let numbers = 0;
    let words = "";
    for (let i = 0; i < 7; i++) {
        const v = item(i);
        if (typeof v === "number") {
            numbers += v;
        } else {
            words = words + v;
        }
    }
    console.log(numbers + " " + words);
    console.log(item(3) + item(4));
}
