function grade(score: any): any {
    return score >= 90 ? "A" : score >= 80 ? "B" : score >= 70 ? "C" : score >= 0 ? "F" : -1;
}

export function run(): void {
    let line = "";
    let s: any = 95;
    while (s > -20) {
        line = line + grade(s) + " ";
        s = s - 12;
    }
    console.log(line);
}
