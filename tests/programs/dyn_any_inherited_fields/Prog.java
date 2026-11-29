class Account {
    String owner;
    int balance;

    Account(String owner, int balance) {
        this.owner = owner;
        this.balance = balance;
    }
}

class Savings extends Account {
    int rate;

    Savings(String owner, int balance, int rate) {
        super(owner, balance);
        this.rate = rate;
    }
}

public class Prog {
    static String yearly(Object a) {
        Savings s = (Savings) a;
        return s.owner + " earns " + (s.balance * s.rate / 100);
    }

    public static void run() {
        Object s = new Savings("ann", 2000, 5);
        System.out.println(yearly(s));
        ((Savings) s).balance = ((Savings) s).balance + 1000;
        ((Savings) s).rate++;
        System.out.println(yearly(s));
        System.out.println(((Savings) s).owner.length() + ((Savings) s).rate);
    }
}
