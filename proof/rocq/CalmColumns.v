From Stdlib Require Import Arith NArith Lia.

(* The leading column is reserved. CUDA's point index starts at zero. *)
Definition bin_address (nspec point bin : nat) : nat :=
  (point + 1) * nspec + bin.

(* Model the loop after __float_as_uint has exposed each word. *)
Fixpoint scan (word : nat -> N) (remaining address : nat) (bits : N) : N :=
  match remaining with
  | O => bits
  | S rest => scan word rest (S address) (N.lor bits (word address))
  end.

Definition column_bits (word : nat -> N) (nspec point : nat) : N :=
  scan word nspec (bin_address nspec point 0) 0%N.

Lemma scan_zero_iff (word : nat -> N) (count address : nat) (bits : N) :
  scan word count address bits = 0%N <->
  bits = 0%N /\ forall bin, bin < count -> word (address + bin) = 0%N.
Proof.
  revert address bits.
  induction count as [| count IH]; intros address bits; simpl.
  - split.
    + intros H. split; [exact H | lia].
    + intros [H _]. exact H.
  - rewrite IH, N.lor_eq_0_iff.
    split.
    + intros [[Hbits Hfirst] Hrest]. split; [exact Hbits |].
      intros [| bin] Hbin.
      * now rewrite Nat.add_0_r.
      * replace (address + S bin) with (S address + bin) by lia.
        apply Hrest. lia.
    + intros [Hbits Hall]. split.
      * split; [exact Hbits |].
        rewrite <- (Nat.add_0_r address).
        apply Hall. lia.
      * intros bin Hbin.
        replace (S address + bin) with (address + S bin) by lia.
        apply Hall. lia.
Qed.

Theorem calm_column_iff_positive_zero (word : nat -> N) (nspec point : nat) :
  column_bits word nspec point = 0%N <->
  forall bin, bin < nspec -> word (bin_address nspec point bin) = 0%N.
Proof.
  unfold column_bits, bin_address.
  rewrite scan_zero_iff, Nat.add_0_r.
  tauto.
Qed.

Theorem active_bin_in_allocation (nspec nsea point bin : nat) :
  point < nsea -> bin < nspec ->
  nspec <= bin_address nspec point bin < (nsea + 1) * nspec.
Proof. unfold bin_address. nia. Qed.

Theorem active_point_has_thread (nsea point : nat) :
  point < nsea ->
  point / 128 < (nsea + 127) / 128 /\
  point mod 128 < 128 /\
  128 * (point / 128) + point mod 128 = point.
Proof.
  intros Hpoint.
  pose proof (Nat.div_mod point 128 ltac:(lia)) as Hthread.
  pose proof (Nat.mod_upper_bound point 128 ltac:(lia)) as Hlane.
  pose proof (Nat.div_mod (nsea + 127) 128 ltac:(lia)) as Hgrid.
  pose proof (Nat.mod_upper_bound (nsea + 127) 128 ltac:(lia)) as Hpadding.
  lia.
Qed.

Theorem initial_guard_iff_positive_zero (word : nat -> N) (nspec nsea : nat) :
  (forall point, point < nsea -> column_bits word nspec point = 0%N) <->
  (forall point bin, point < nsea -> bin < nspec ->
     word (bin_address nspec point bin) = 0%N).
Proof.
  split.
  - intros H point bin Hpoint Hbin.
    apply (proj1 (calm_column_iff_positive_zero word nspec point) (H point Hpoint)).
    exact Hbin.
  - intros H point Hpoint.
    apply calm_column_iff_positive_zero.
    intros bin Hbin. exact (H point bin Hpoint Hbin).
Qed.

Print Assumptions active_bin_in_allocation.
Print Assumptions active_point_has_thread.
Print Assumptions initial_guard_iff_positive_zero.
