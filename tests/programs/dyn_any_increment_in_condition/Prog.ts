export function run(): void {
    let i: any = 0;
    let seen = "";
    while (i++ < 3) {
        seen = seen + i;
    }
    console.log(seen + " " + i);
    let j: any = 5;
    while (--j > 1) {
        seen = seen + "-" + j;
    }
    console.log(seen + " " + j);
}
