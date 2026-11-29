let status: any = 0;

function setStatus(value: any): void {
    status = value;
}

function describe(): string {
    return "status " + status;
}

export function run(): void {
    console.log(describe());
    setStatus("ready");
    console.log(describe());
    setStatus(3);
    console.log(describe());
}
