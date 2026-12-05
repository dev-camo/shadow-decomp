import { X } from "lucide-react";
import { useEffect } from "react";
import type * as React from "react";
import { cn } from "../../lib/utils.ts";
import { Button } from "./button.tsx";

interface SheetProps {
  open: boolean;
  expanded?: boolean;
  onClose: () => void;
  ariaLabel: string;
  children: React.ReactNode;
}

export function Sheet({
  open,
  expanded = false,
  onClose,
  ariaLabel,
  children,
}: SheetProps) {
  useEffect(() => {
    if (!open) return;
    const onKey = (e: KeyboardEvent) => {
      if (e.key === "Escape") onClose();
    };
    window.addEventListener("keydown", onKey);
    return () => window.removeEventListener("keydown", onKey);
  }, [open, onClose]);

  if (!open) return null;

  return (
    <div
      className="fixed inset-0 z-50 flex justify-end bg-black/45"
      onClick={onClose}
    >
      <aside
        role="dialog"
        aria-modal="true"
        aria-label={ariaLabel}
        onClick={(e) => e.stopPropagation()}
        className={cn(
          "flex h-full w-full flex-col border-l border-border bg-card text-card-foreground shadow-2xl transition-[max-width] duration-150",
          expanded ? "max-w-5xl" : "max-w-3xl",
        )}
      >
        {children}
      </aside>
    </div>
  );
}

export function SheetHeader({
  className,
  onClose,
  actions,
  children,
}: {
  className?: string;
  onClose: () => void;
  actions?: React.ReactNode;
  children: React.ReactNode;
}) {
  return (
    <div
      className={cn(
        "flex items-start justify-between gap-3 border-b border-border px-4 py-3 sm:px-5 sm:py-3.5",
        className,
      )}
    >
      <div className="min-w-0 flex-1">{children}</div>
      <div className="flex shrink-0 items-center gap-1.5">
        {actions}
        <Button variant="ghost" size="icon" onClick={onClose} aria-label="Close">
          <X className="h-4 w-4" />
        </Button>
      </div>
    </div>
  );
}

export function SheetBody({
  className,
  ...props
}: React.HTMLAttributes<HTMLDivElement>) {
  return (
    <div
      className={cn("flex-1 space-y-4 overflow-y-auto p-4 sm:p-5", className)}
      {...props}
    />
  );
}
