export function run(): void {
    let sum: any = 0;
    for (let i: any = 1; i <= 10; i++) {
        sum += i;
    }
    console.log(sum);
    let line: any = "";
    for (let j: any = 0; j < 4; j++) {
        line = line + j;
    }
    console.log(line);
}
