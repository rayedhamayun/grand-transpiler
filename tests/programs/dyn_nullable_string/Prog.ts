let nickname: any = null;

function greeting(): string {
    return nickname === null ? "hello stranger" : "hello " + nickname;
}

export function run(): void {
    console.log(greeting());
    nickname = "sam";
    console.log(greeting());
}
