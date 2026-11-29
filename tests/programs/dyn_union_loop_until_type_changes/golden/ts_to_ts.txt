export function run(): void {
    let v: any = 0;
    let steps = 0;
    while (typeof v === "number") {
        v = v > 3 ? "done after " + v : v + 1;
        steps++;
    }
    console.log(v + " in " + steps);
    let w: any = "start";
    while (typeof w === "string") {
        w = w.length > 7 ? w.length : w + "+";
    }
    console.log(w * 2);
}
