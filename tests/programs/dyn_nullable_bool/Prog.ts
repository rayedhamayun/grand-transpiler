let answer: any = null;

function decide(yes: boolean): void {
    answer = yes;
}

function show(): string {
    if (answer === null) {
        return "undecided";
    }
    return answer ? "yes" : "no";
}

export function run(): void {
    console.log(show());
    decide(true);
    console.log(show());
    decide(false);
    console.log(show());
}
