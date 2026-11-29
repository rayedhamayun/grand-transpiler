export function run(): void {
    let s: any = "";
    for (let i = 1; i <= 4; i++) {
        s += i;
        s += i < 4 ? "," : ";";
    }
    console.log(s);
    let n: any = 2;
    s += n * 3;
    s += "-" + n;
    console.log(s + " " + s.length);
}
