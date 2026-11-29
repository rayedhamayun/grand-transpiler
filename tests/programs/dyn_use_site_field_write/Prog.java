class Account {
    int balance = 0;
    String owner = "";
}

public class Prog {
    public static void open(Account account, String who) {
        account.owner = who;
        account.balance = 100;
    }

    public static void run() {
        Account a = new Account();
        a.owner = "kim";
        System.out.println(a.owner + " " + a.balance);
    }
}
